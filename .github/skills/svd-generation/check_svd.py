import argparse
import importlib.util
import json
import sys
from importlib.machinery import SourceFileLoader
from pathlib import Path

from cmsis_svd.parser import SVDParser
from jinja2 import Environment, FileSystemLoader
from lxml import etree


ROOT = Path(__file__).resolve().parents[3]


def load_generator():
    path = ROOT / "templates" / "generator" / "generateDefinition.py.in"
    loader = SourceFileLoader("svd_skill_generator", str(path))
    spec = importlib.util.spec_from_loader(loader.name, loader)
    if spec is None or spec.loader is None:
        raise RuntimeError(f"Unable to load generator: {path}")
    generator = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(generator)
    return generator


def main():
    parser = argparse.ArgumentParser(
        description="Validate an SVD against an existing XSD and render C++ conformance outputs."
    )
    parser.add_argument("--svd", required=True, type=Path)
    parser.add_argument("--schema", required=True, type=Path)
    parser.add_argument("--output", required=True, type=Path, help="Existing empty output directory")
    parser.add_argument("--atomic-aliases", type=Path, help="Optional generator atomic-alias JSON")
    args = parser.parse_args()

    if not args.output.is_dir() or any(args.output.iterdir()):
        parser.error("--output must be an existing empty directory")

    xml_parser = etree.XMLParser(resolve_entities=False, no_network=True)
    schema = etree.XMLSchema(etree.parse(str(args.schema), xml_parser))
    schema.assertValid(etree.parse(str(args.svd), xml_parser))

    generator = load_generator()
    aliases = {}
    if args.atomic_aliases:
        with args.atomic_aliases.open(encoding="utf-8") as source:
            aliases = json.load(source)
    constraints = generator.load_write_constraint_ranges(args.svd)
    alternates = generator.load_alternate_registers(args.svd)
    device = SVDParser.for_xml_file(args.svd).get_device()
    peripherals = sorted(
        (
            generator.build_peripheral(peripheral, aliases, constraints, alternates)
            for peripheral in device.peripherals or []
        ),
        key=lambda peripheral: peripheral["base_address"],
    )
    identifiers = [peripheral["identifier"] for peripheral in peripherals]
    if not identifiers:
        raise ValueError(f"No peripherals found in {args.svd}")
    if len(identifiers) != len(set(identifiers)):
        raise ValueError("Peripheral names collide after conversion to C++ identifiers")

    environment = Environment(
        loader=FileSystemLoader(ROOT / "templates"), trim_blocks=True, lstrip_blocks=True
    )
    environment.filters["cpp_string"] = generator.cpp_string
    template = environment.get_template("peripherals/single.jinja2")
    for peripheral in peripherals:
        path = args.output / f'{peripheral["identifier"]}.hpp'
        path.write_text(template.render(peripheral=peripheral), encoding="utf-8")
    conformance = environment.get_template("peripherals/conformance.jinja2")
    (args.output / "TypeSafeRegisterConformance.cpp").write_text(
        conformance.render(peripherals=peripherals), encoding="utf-8"
    )
    print(f"XSD validation passed: {args.svd} (schema: {args.schema})")
    print(f"Rendered {len(peripherals)} peripheral headers and conformance source in {args.output}")
    print("C++ compilation, device correctness, and runtime behavior have not been checked.")


if __name__ == "__main__":
    sys.dont_write_bytecode = True
    main()
