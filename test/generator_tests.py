import importlib.util
import pathlib
import sys
from copy import copy
from importlib.machinery import SourceFileLoader
from types import SimpleNamespace

from cmsis_svd.model import SVDRegisterCluster, SVDRegisterClusterArray
from cmsis_svd.parser import SVDParser
from jinja2 import Environment, FileSystemLoader


def load_generator(path):
    loader = SourceFileLoader("typesafe_register_generator", str(path))
    spec = importlib.util.spec_from_loader("typesafe_register_generator", loader)
    if spec is None or spec.loader is None:
        raise RuntimeError("Unable to load configured generator")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    generator = load_generator(sys.argv[1])
    device = SVDParser.for_xml_file(pathlib.Path(sys.argv[2])).get_device()
    constraint_ranges = generator.load_write_constraint_ranges(sys.argv[2])
    aliases = {
        "FIXTURE.CONTROL": {
            "set": 0x40000100,
            "clear": 0x40000104,
            "toggle": 0x40000108,
        }
    }
    peripheral = generator.build_peripheral(
        device.peripherals[0],
        aliases,
        constraint_ranges,
        generator.load_alternate_registers(sys.argv[2]),
    )

    assert peripheral["registers"][1]["alternate_register"] == "CONTROL"
    mode = peripheral["registers"][0]["fields"][0]
    assert (
        mode["write_constraint"]["kind"]
        == "details::WriteConstraintKind::Enumerated"
    )
    assert [value["value"] for value in mode["enum_values"]] == [0, 1]
    level = peripheral["registers"][0]["fields"][1]
    assert level["write_constraint"]["minimum"] == 2
    assert level["write_constraint"]["maximum"] == 7

    array = peripheral["arrays"][0]
    assert array["offset"] == 0x24
    assert array["cluster_path"] == "CHANNEL"
    assert [index["label"] for index in array["indices"]] == ["A", "B"]
    channel = peripheral["clusters"]["children"][0]
    assert channel["identifier"] == "CHANNEL"
    assert channel["children"][0]["identifier"] == "CONFIG"
    assert channel["children"][0]["registers"][0]["name"] == "VALUE"
    assert channel["children"][0]["registers"][0]["offset"] == 0x30
    assert [cluster["identifier"] for cluster in peripheral["clusters"]["children"][1:]] == ["PORT0", "PORT1"]
    ports = [register for register in peripheral["registers"] if register["cluster_path"].startswith("PORT")]
    assert [(register["name"], register["offset"]) for register in ports] == [("DATA", 0x60), ("DATA", 0x80)]
    control = next(register for register in peripheral["registers"] if register["name"] == "CONTROL")
    assert control["atomic_aliases"] == aliases["FIXTURE.CONTROL"]

    inherited = next(register for register in peripheral["registers"] if register["name"] == "CONTROL_COPY")
    assert len(inherited["fields"]) == 2
    assert inherited["fields"][0]["write_constraint"]["kind"] == "details::WriteConstraintKind::Enumerated"
    assert inherited["fields"][1]["write_constraint"]["minimum"] == 2
    wide = next(register for register in peripheral["registers"] if register["name"] == "STATUS64")
    assert wide["width"] == 64
    assert wide["reset_mask"] == 0xFFFFFFFF00000000
    assert wide["protection"] == "s"
    assert wide["fields"][0]["read_action"] == "details::ReadAction::Clear"
    assert wide["fields"][1]["modified_write_value"] == "details::ModifiedWriteValue::OneToClear"

    clusterless = SimpleNamespace(**{
        name: getattr(device.peripherals[0], name)
        for name in ("name", "base_address", "description", "group_name", "interrupts", "address_blocks")
    })
    clusterless.registers = [
        copy(register)
        for register in device.peripherals[0].registers or []
        if getattr(register, "parent", None) is device.peripherals[0]
        and not isinstance(register, (SVDRegisterCluster, SVDRegisterClusterArray))
    ]
    for register in clusterless.registers:
        register.parent = clusterless
    clusterless_model = generator.build_peripheral(clusterless, {})
    assert any(register["name"] == "CONTROL" for register in clusterless_model["registers"])
    assert not clusterless_model["clusters"]["children"]

    template_root = pathlib.Path(__file__).resolve().parents[1] / "templates"
    environment = Environment(loader=FileSystemLoader(template_root), trim_blocks=True, lstrip_blocks=True)
    environment.filters["cpp_string"] = generator.cpp_string
    rendered = environment.get_template("peripherals/single.jinja2").render(peripheral=peripheral)
    generated_features = [
        line.strip()
        for line in rendered.splitlines()
        if line.strip().startswith(
            (
                "template<std::uintptr_t BaseAddress, typename Backend",
                "using CONTROL = BasicRegister<Backend",
                "using CONTROL_COPY = BasicRegister<Backend",
                "using STATUS64 = BasicRegister<Backend",
                "using CHANNEL_DATA_s = BasicRegisterArray<Backend",
                'inline constexpr auto READY = BitField',
                'inline constexpr auto ACK = BitField',
                "BaseAddress + (0x40000100U - base_address)",
                "BaseAddress + (0x40000104U - base_address)",
                "BaseAddress + (0x40000108U - base_address)",
                'details::RegisterArrayInfo{ "DATA%s", BaseAddress',
                'static_assert(addressLayoutIsValid()',
                'using DATA_s = typename Peripheral<BaseAddress, Backend>::CHANNEL_DATA_s;',
                'using VALUE = typename Peripheral<BaseAddress, Backend>::CHANNEL_CONFIG_VALUE;',
                'using DATA = typename Peripheral<BaseAddress, Backend>::PORT',
            )
        )
    ]
    golden = pathlib.Path(__file__).with_name("fixtures") / "generator.golden"
    assert generated_features == golden.read_text(encoding="utf-8").splitlines()

    derived_peripheral = generator.build_peripheral(
        device.peripherals[1],
        {},
        constraint_ranges,
        generator.load_alternate_registers(sys.argv[2]),
    )
    assert derived_peripheral["name"] == "FIXTURE_COPY"
    assert any(register["name"] == "STATUS64" for register in derived_peripheral["registers"])
    derived_mode = next(register for register in derived_peripheral["registers"] if register["name"] == "CONTROL")[ "fields"][0]
    assert derived_mode["write_constraint"]["kind"] == "details::WriteConstraintKind::Enumerated"
    assert derived_peripheral["derived_from"] == "FIXTURE"
    derived_rendered = environment.get_template("peripherals/single.jinja2").render(peripheral=derived_peripheral)
    assert "struct Peripheral : FIXTURE::Peripheral<BaseAddress, Backend>" in derived_rendered
    assert "concept HasSTATUS64" in derived_rendered
    assert "concept PeripheralModel" in derived_rendered

    chip_registers = {}
    svd_root = pathlib.Path(__file__).resolve().parents[1] / "svd" / "data" / "TexasInstruments"
    for name, count, width in (("TMP117", 10, 16), ("ADS114S08B", 18, 8)):
        path = svd_root / (name + ".svd")
        chip = SVDParser.for_xml_file(path).get_device()
        model = generator.build_peripheral(
            chip.peripherals[0], {}, generator.load_write_constraint_ranges(path)
        )
        assert len(model["registers"]) == count
        assert all(register["width"] == width for register in model["registers"])
        offsets = sorted(register["offset"] for register in model["registers"])
        assert all(right >= left + width // 8 for left, right in zip(offsets, offsets[1:]))
        assert all(
            sum(((1 << field["width"]) - 1) << field["offset"] for field in register["fields"])
            == (1 << width) - 1
            for register in model["registers"]
        )
        environment.get_template("peripherals/single.jinja2").render(peripheral=model)
        chip_registers[name] = {register["name"]: register for register in model["registers"]}

    tmp117 = chip_registers["TMP117"]
    assert tmp117["TEMP_RESULT"]["read_action"] == "details::ReadAction::Modify"
    assert tmp117["DEVICE_ID"]["offset"] // 2 == 0x0F
    assert all(tmp117[name]["reset_mask"] == 0 for name in ("EEPROM1", "EEPROM2", "EEPROM3"))
    configuration = {field["name"]: field for field in tmp117["CONFIGURATION"]["fields"]}
    assert configuration["DATA_READY"]["read_action"] == "details::ReadAction::Clear"
    assert configuration["HIGH_ALERT"]["read_action"] == "details::ReadAction::Modify"
    ads114s08b = chip_registers["ADS114S08B"]
    data_rate = {field["name"]: field for field in ads114s08b["DATARATE"]["fields"]}
    assert data_rate["RESERVED_4"]["write_constraint"] == {
        "kind": "details::WriteConstraintKind::Range", "minimum": 1, "maximum": 1
    }
    assert [value["value"] for value in data_rate["DR"]["enum_values"]] == list(range(15))
    assert ads114s08b["STATUS"]["fields"][-1]["modified_write_value"] == "details::ModifiedWriteValue::None"


if __name__ == "__main__":
    main()
