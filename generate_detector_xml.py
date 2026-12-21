import pandas as pd
import xml.etree.ElementTree as ET
from pathlib import Path

# --------------------------------------------------
# FILE PATHS
# --------------------------------------------------

CSV_FILE = Path("data/dimension.csv")
CURRENT_XML = Path("config/detector.xml")
OUTPUT_XML = Path("config/detector.generated.xml")


# --------------------------------------------------
# READ AND VALIDATE CSV
# --------------------------------------------------

df = pd.read_csv(CSV_FILE)

required = [
    "volume_id",
    "layer_id",
    "geometry",
    "z_min(mm)",
    "z_max(mm)",
    "r_min",
    "r_max",
    "inner_radius(mm)",
    "outer_radius(mm)"
]

missing = set(required) - set(df.columns)

if missing:
    raise ValueError(f"Missing CSV columns: {missing}")

if len(df) != 48:
    raise ValueError(f"Expected 48 rows, found {len(df)}")

if df[["volume_id", "layer_id", "geometry",
       "z_min(mm)", "z_max(mm)"]].isnull().any().any():
    raise ValueError("CSV contains missing required values.")

if df.duplicated(["volume_id", "layer_id"]).any():
    raise ValueError("Duplicate volume_id/layer_id combinations.")

if not set(df["geometry"].unique()).issubset({0, 1}):
    raise ValueError("Invalid geometry values. Expected 0 or 1.")


# --------------------------------------------------
# PRESERVE EXISTING CONFIGURATION
# --------------------------------------------------

old_root = ET.parse(CURRENT_XML).getroot()

block_mask = old_root.get("blockMask", "1" * 48)

if len(block_mask) != 48 or set(block_mask) - {"0", "1"}:
    raise ValueError("Existing blockMask must contain 48 binary digits.")

old_flags = {}

for volume in old_root.find("Volumes"):
    block_id = int(volume.get("blockID"))

    old_flags[block_id] = (
        volume.get("enabled", "1"),
        volume.get("visible", "1")
    )


# --------------------------------------------------
# CREATE DETECTOR XML
# --------------------------------------------------

root = ET.Element("Detector", {
    "name": "TrackML-Geant4-Detector",
    "units": "mm",
    "detectorType": "Tracker",
    "blockMask": block_mask
})

ET.SubElement(root, "World", {
    "xHalf": "3000",
    "yHalf": "3000",
    "zHalf": "3500"
})


# --------------------------------------------------
# MATERIAL DEFINITIONS
# --------------------------------------------------

materials = ET.SubElement(root, "Materials")

ET.SubElement(materials, "Material", {
    "name": "Silicon",
    "geant4": "G4_Si"
})

ET.SubElement(materials, "Material", {
    "name": "Carbon",
    "geant4": "G4_C"
})

ET.SubElement(materials, "Material", {
    "name": "FR4",
    "density": "1.85"
})


# --------------------------------------------------
# VOLUME DEFINITIONS
# --------------------------------------------------

volumes = ET.SubElement(root, "Volumes")


def add_volume(
    block_id,
    volume_id,
    layer_id,
    geometry,
    geometry_id,
    material,
    volume_type,
    z_min,
    z_max,
    inner_radius,
    outer_radius
):

    enabled, visible = old_flags.get(block_id, ("1", "1"))

    ET.SubElement(volumes, "Volume", {
        "blockID": str(block_id),
        "volumeID": str(volume_id),
        "layerID": str(layer_id),
        "geometry": geometry,
        "geometryID": str(geometry_id),
        "material": material,
        "type": volume_type,
        "enabled": enabled,
        "visible": visible,
        "zMin": str(round(z_min, 5)),
        "zMax": str(round(z_max, 5)),
        "innerRadius": str(round(inner_radius, 5)),
        "outerRadius": str(round(outer_radius, 5))
    })


# --------------------------------------------------
# GENERATE THREE COMPONENTS PER CSV ROW
# --------------------------------------------------

for i, row in df.reset_index(drop=True).iterrows():

    volume_id = int(row["volume_id"])
    layer_id = int(row["layer_id"])
    geometry_id = int(row["geometry"])

    z_min = float(row["z_min(mm)"])
    z_max = float(row["z_max(mm)"])

    # Select geometry and appropriate radius columns

    if geometry_id == 0:

        geometry = "barrel"

        inner = float(row["r_min"])
        outer = float(row["r_max"])

    elif geometry_id == 1:

        geometry = "endcap"

        inner = float(row["inner_radius(mm)"])
        outer = float(row["outer_radius(mm)"])

    else:

        raise ValueError(f"Unknown geometry in CSV row {i}")

    # Validate dimensions

    if z_max <= z_min or inner < 0 or outer <= inner:
        raise ValueError(f"Invalid dimensions in CSV row {i}")

    # --------------------------------------------------
    # SILICON - ACTIVE MATERIAL
    # --------------------------------------------------

    add_volume(
        i,
        volume_id,
        layer_id,
        geometry,
        geometry_id,
        "Silicon",
        "active",
        z_min,
        z_max,
        inner,
        outer
    )

    # --------------------------------------------------
    # CARBON AND FR4 - PASSIVE MATERIALS
    # --------------------------------------------------

    if geometry == "barrel":

        # Carbon inside Silicon
        # FR4 outside Silicon

        carbon_z_min = z_min
        carbon_z_max = z_max

        fr4_z_min = z_min
        fr4_z_max = z_max

        carbon_inner = inner - 2
        carbon_outer = inner

        fr4_inner = outer
        fr4_outer = outer + 2

    else:

        # Carbon before Silicon in Z
        # FR4 after Silicon in Z

        carbon_z_min = z_min - 2
        carbon_z_max = z_min

        fr4_z_min = z_max
        fr4_z_max = z_max + 2

        carbon_inner = inner
        carbon_outer = outer

        fr4_inner = inner
        fr4_outer = outer

    if carbon_inner < 0:
        raise ValueError(f"Invalid Carbon radius in assembly {i}")

    # --------------------------------------------------
    # CARBON - PASSIVE MATERIAL
    # --------------------------------------------------

    add_volume(
        48 + 2 * i,
        volume_id,
        layer_id,
        geometry,
        geometry_id,
        "Carbon",
        "passive",
        carbon_z_min,
        carbon_z_max,
        carbon_inner,
        carbon_outer
    )

    # --------------------------------------------------
    # FR4 - PASSIVE MATERIAL
    # --------------------------------------------------

    add_volume(
        49 + 2 * i,
        volume_id,
        layer_id,
        geometry,
        geometry_id,
        "FR4",
        "passive",
        fr4_z_min,
        fr4_z_max,
        fr4_inner,
        fr4_outer
    )


# --------------------------------------------------
# FINAL VALIDATION
# --------------------------------------------------

if len(volumes) != 144:
    raise ValueError(
        f"Expected 144 volumes, generated {len(volumes)}"
    )

if len(df) != 48:
    raise ValueError("Expected exactly 48 detector assemblies.")


# --------------------------------------------------
# WRITE GENERATED XML
# --------------------------------------------------

ET.indent(root, space="    ")

tree = ET.ElementTree(root)

tree.write(
    OUTPUT_XML,
    encoding="utf-8",
    xml_declaration=True
)


# --------------------------------------------------
# GENERATION SUMMARY
# --------------------------------------------------

print("\nXML GENERATION SUCCESSFUL!")
print("--------------------------------")
print("CSV rows:", len(df))
print("Silicon volumes: 48")
print("Carbon volumes: 48")
print("FR4 volumes: 48")
print("Total volumes:", len(volumes))
print("Block mask preserved:", block_mask)
print("Output file:", OUTPUT_XML)
print("--------------------------------")
