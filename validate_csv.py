import pandas as pd

FILE = "data/dimension.csv"

EXPECTED_COUNTS = {
    7: 7, 8: 4, 9: 7,
    12: 6, 13: 4, 14: 6,
    16: 6, 17: 2, 18: 6
}

REQUIRED_COLUMNS = [
    "volume_id", "layer_id", "geometry",
    "z_min(mm)", "z_max(mm)",
    "inner_radius(mm)", "outer_radius(mm)",
    "r_min", "r_max"
]

errors = []

try:
    df = pd.read_csv(FILE)

    print("=" * 45)
    print("       CSV VALIDATION REPORT")
    print("=" * 45)

    print("File:", FILE)
    print("Total records:", len(df))

    missing_columns = [
        col for col in REQUIRED_COLUMNS
        if col not in df.columns
    ]

    if missing_columns:
        raise ValueError(f"Missing columns: {missing_columns}")

    print("\nRecords by volume ID:")
    counts = df["volume_id"].value_counts().sort_index()

    for volume, count in counts.items():
        print(f"Volume {volume}: {count}")

    print("\nGeometry counts:")
    print("Barrel (0):", (df["geometry"] == 0).sum())
    print("Endcap (1):", (df["geometry"] == 1).sum())

    print("\nChecking expected volume counts...")

    actual_counts = {
        int(k): int(v) for k, v in counts.items()
    }

    if actual_counts == EXPECTED_COUNTS:
        print("PASS: All volume counts are correct.")
    else:
        errors.append("Volume IDs or record counts are incorrect.")

    # Check missing values
    for col in REQUIRED_COLUMNS:
        if df[col].isna().any():
            errors.append(f"Missing values in {col}")

    # Check valid geometry types
    if not df["geometry"].isin([0, 1]).all():
        errors.append("Invalid geometry type found.")

    # Check Z dimensions
    z_min = pd.to_numeric(df["z_min(mm)"], errors="coerce")
    z_max = pd.to_numeric(df["z_max(mm)"], errors="coerce")

    if z_min.isna().any() or z_max.isna().any():
        errors.append("Invalid Z dimension values.")
    elif not (z_min < z_max).all():
        errors.append("Some records have invalid Z dimensions.")

    # Check barrel radii
    barrel = df[df["geometry"] == 0]
    r_min = pd.to_numeric(barrel["r_min"], errors="coerce")
    r_max = pd.to_numeric(barrel["r_max"], errors="coerce")

    if r_min.isna().any() or r_max.isna().any():
        errors.append("Invalid barrel radius values.")
    elif not ((r_min >= 0) & (r_min < r_max)).all():
        errors.append("Invalid barrel inner/outer radii.")

    # Check endcap radii
    endcap = df[df["geometry"] == 1]
    inner = pd.to_numeric(endcap["inner_radius(mm)"], errors="coerce")
    outer = pd.to_numeric(endcap["outer_radius(mm)"], errors="coerce")

    if inner.isna().any() or outer.isna().any():
        errors.append("Invalid endcap radius values.")
    elif not ((inner >= 0) & (inner < outer)).all():
        errors.append("Invalid endcap inner/outer radii.")

    print("\nValidation result:")

    if errors:
        print("FAILED:", len(errors), "issue(s) found.")
        for error in errors:
            print("-", error)
    else:
        print("SUCCESS: All validation checks passed!")

except FileNotFoundError:
    print("ERROR: CSV file not found:", FILE)

except Exception as e:
    print("ERROR:", e)
