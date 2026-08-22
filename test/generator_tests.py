import importlib.util
import pathlib
import sys

from cmsis_svd.parser import SVDParser


def load_generator(path):
    spec = importlib.util.spec_from_file_location(
        "typesafe_register_generator", path
    )
    if spec is None or spec.loader is None:
        raise RuntimeError("Unable to load configured generator")
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module


def main():
    generator = load_generator(sys.argv[1])
    device = SVDParser.for_xml_file(pathlib.Path(sys.argv[2])).get_device()
    constraint_ranges = generator.load_write_constraint_ranges(sys.argv[2])
    peripheral = generator.build_peripheral(
        device.peripherals[0], {}, constraint_ranges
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


if __name__ == "__main__":
    main()
