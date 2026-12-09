# TrackML Geant4 Detector — Geometry Documentation

## 1. Overview

The detector geometry is constructed using Geant4 from the
CSV file `data/dimension.csv`.

The CSV describes detector volumes belonging to three
subsystems:
- Pixel detector
- Short-strip detector
- Long-strip detector

The current implementation constructs 48 detector volumes.

## 2. CSV Structure

The CSV contains 14 columns:

| Column | Description |
|---|---|
| volume_id | Detector subsystem identifier |
| layer_id | Layer identifier |
| geometry | 0 = Barrel, 1 = Endcap |
| x_min(mm), x_max(mm) | X coordinate bounds |
| y_min(mm), y_max(mm) | Y coordinate bounds |
| z_min(mm), z_max(mm) | Z coordinate bounds |
| radius(mm) | Radius information |
| inner_radius(mm) | Inner radius |
| outer_radius(mm) | Outer radius |
| r_min | Minimum barrel radius |
| r_max | Maximum barrel radius |

All dimensions are expressed in millimetres.

## 3. Detector Subsystems

| Volume IDs | Subsystem | Records |
|---|---|---:|
| 7, 8, 9 | Pixel | 18 |
| 12, 13, 14 | Short-strip | 16 |
| 16, 17, 18 | Long-strip | 14 |
| **Total** | | **48** |

## 4. Barrel and Endcap Geometry

The detector consists of two geometric configurations.

### Barrel

- Geometry identifier: 0
- Inner radius: `r_min`
- Outer radius: `r_max`
- Extends along the Z-axis.

### Endcap

- Geometry identifier: 1
- Inner radius: `inner_radius(mm)`
- Outer radius: `outer_radius(mm)`
- Positioned along the Z-axis at the positive and negative ends.

## 5. Geant4 Implementation

The detector volumes are constructed using `G4Tubs`.

For each CSV record:

- Inner and outer radii define the cylindrical boundaries.
- Half-length along Z is calculated as:

  `halfZ = (zMax - zMin) / 2`

- Centre position along Z is calculated as:

  `zCenter = (zMax + zMin) / 2`

- Each volume is placed inside the world volume using `G4PVPlacement`.

The implementation uses silicon (`G4_Si`) as the detector material.

## 6. Visualization Colour Scheme

| Subsystem | Colour |
|---|---|
| Pixel | Blue |
| Short-strip | Green |
| Long-strip | Orange |

Colours are assigned using Geant4's `G4VisAttributes`
based on the volume ID.

## 7. Validation

The CSV validation script uses Python and pandas.

Validation checks include:
- Expected volume IDs and record counts.
- Missing values in required columns.
- Valid geometry identifiers.
- Valid Z dimensions.
- Valid barrel and endcap radii.

Validation result: SUCCESS.

## 8. Geometry Verification

The Geant4 implementation successfully constructed
48 detector volumes.

The reported overlap checks passed for the constructed
volumes.

The detector was successfully displayed using Geant4
OpenGL visualization with software rendering.

## 9. Current Scope and Limitations

The current implementation represents detector geometry
using aggregate cylindrical volumes.

It does not reconstruct individual sensor modules,
supports, or detailed mechanical structures.

Future improvements may include:
- More detailed detector components.
- Improved visualization and camera controls.
- Particle tracking and hit visualization.
- Additional geometry validation.
