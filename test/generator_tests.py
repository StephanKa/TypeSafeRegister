import importlib.util
import pathlib
import sys
from importlib.machinery import SourceFileLoader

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
    assert [cluster["identifier"] for cluster in peripheral["clusters"]["children"][1:]] == ["PORT0", "PORT1"]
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

    template_root = pathlib.Path(__file__).resolve().parents[1] / "templates"
    environment = Environment(loader=FileSystemLoader(template_root), trim_blocks=True, lstrip_blocks=True)
    environment.filters["cpp_string"] = generator.cpp_string
    rendered = environment.get_template("peripherals/single.jinja2").render(peripheral=peripheral)
    generated_features = [
        line.strip()
        for line in rendered.splitlines()
        if line.strip().startswith(
            (
                "template<std::uintptr_t BaseAddress>",
                "using CONTROL = PolicyRegister",
                "using CONTROL_COPY = PolicyRegister",
                "using STATUS64 = PolicyRegister",
                'inline constexpr auto READY = BitField',
                'inline constexpr auto ACK = BitField',
                "BaseAddress + (0x40000100U - base_address)",
                "BaseAddress + (0x40000104U - base_address)",
                "BaseAddress + (0x40000108U - base_address)",
                'details::RegisterArrayInfo{ "DATA%s", BaseAddress',
                'static_assert(addressLayoutIsValid()',
                'using DATA_s = typename Peripheral<BaseAddress>::CHANNEL_DATA_s;',
                'using VALUE = typename Peripheral<BaseAddress>::CHANNEL_CONFIG_VALUE;',
                'using DATA = typename Peripheral<BaseAddress>::PORT',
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
    assert "struct Peripheral : FIXTURE::Peripheral<BaseAddress>" in derived_rendered
    assert "concept HasSTATUS64" in derived_rendered
    assert "concept PeripheralModel" in derived_rendered


if __name__ == "__main__":
    main()
