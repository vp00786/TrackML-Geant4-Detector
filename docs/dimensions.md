# TrackML Geant4 Detector — Geometry Documentation

## 1. Overview

The detector geometry is constructed using Geant4, with detector dimensions loaded from the XML configuration file:

`config/detector.xml`

The original detector dimensions were obtained from the TrackML dataset and converted from CSV into XML.

The detector consists of three subsystems:
- Pixel detector
- Short-strip detector
- Long-strip detector

The XML configuration contains 48 detector records. Each record generates three Geant4 components: Silicon, Carbon and FR4.

**Total constructed components: 144.**

## 2. XML Configuration

The detector configuration is stored in `config/detector.xml`.

The XML file defines:

- World dimensions.
- Material properties.
- Detector volume identifiers.
- Layer identifiers.
- Geometry type.
- Z-axis boundaries.
- Inner and outer radii.

All detector dimensions are expressed in millimetres.

### XML Structure

The configuration contains three main sections:

| Element | Description |
|---|---|
| World | Defines the simulation world dimensions |
| Materials | Defines Silicon, Carbon and FR4 materials |
| Volumes | Contains the 48 detector geometry records |

### Detector Volume Attributes

| Attribute | Description |
|---|---|
| volumeID | Detector subsystem identifier |
| layerID | Detector layer identifier |
| geometry | Barrel or Endcap |
| geometryID | 0 = Barrel, 1 = Endcap |
| zMin | Minimum Z coordinate |
| zMax | Maximum Z coordinate |
| innerRadius | Inner cylindrical radius |
| outerRadius | Outer cylindrical radius |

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

- Geometry identifier: 0.
- Inner radius obtained from `r_min`.
- Outer radius obtained from `r_max`.
- Extends along the Z-axis.
- Carbon and FR4 support layers are positioned radially around the Silicon volume.

### Endcap

- Geometry identifier: 1.
- Inner radius obtained from `inner_radius(mm)`.
- Outer radius obtained from `outer_radius(mm)`.
- Positioned at positive and negative Z coordinates.
- Carbon and FR4 support layers are positioned axially before and after the Silicon volume.

## 5. Materials

The implementation uses three detector materials:

| Component | Geant4 Material | Description |
|---|---|---|
| Silicon | G4_Si | Active detector material |
| Carbon | G4_C | Passive support material |
| FR4 | Custom FR4 | Approximation using silicon dioxide and polyethylene |

The FR4 material is defined with:
- Density: 1.85 g/cm³.
- Silicon dioxide: 60%.
- Polyethylene: 40%.

Carbon and FR4 support thicknesses are configured in the XML file.

## 6. Geant4 Implementation

The detector geometry is constructed using Geant4's `G4Tubs` cylindrical solid.

For each XML detector record:

- Inner and outer radii define the cylindrical boundaries.
- Half-length along Z is calculated as:

  `halfZ = (zMax - zMin) / 2`

- Centre position along Z is calculated as:

  `zCenter = (zMax + zMin) / 2`

- Each component is placed inside the world volume using `G4PVPlacement`.

The implementation uses TinyXML2 to parse the XML configuration.

Runtime detector construction does not read the original CSV file.

## 7. Visualization Colour Scheme

| Component | Colour |
|---|---|
| Silicon | Blue |
| Carbon | Grey |
| FR4 | Green |

Colours are assigned using Geant4's `G4VisAttributes`.

## 8. Validation

The XML configuration and detector construction include validation checks for:

- Successful XML file loading.
- Required XML elements and attributes.
- Valid geometry identifiers.
- Positive world dimensions.
- Valid inner and outer radii.
- Valid Z dimensions.
- Barrel Carbon layer radial clearance.
- Detector dimensions fitting inside the world.
- Expected detector record count.

### Validation Results

| Validation | Result |
|---|---|
| XML configuration loaded | PASS |
| Detector records validated | 48 |
| Silicon components constructed | 48 |
| Carbon components constructed | 48 |
| FR4 components constructed | 48 |
| Total components constructed | 144 |
| ROOT output file | PASS |
| ROOT tree (`MuonData`) | PASS |
| Simulation entries | 1,000 |

Geant4 placement overlap checking is enabled during geometry construction.

## 9. Simulation Output

The simulation produces ROOT output containing particle simulation information.

The ROOT file is:

`muon_simulation.root`

The ROOT tree is:

`MuonData`

The validated simulation output contains 1,000 entries.

## 10. Current Scope and Limitations

The current implementation represents detector geometry using aggregate cylindrical volumes.

It does not reconstruct individual sensor modules, their azimuthal positions, supports or detailed mechanical structures.

The CSV dataset is retained as the original source of detector dimensions, while XML is used for runtime configuration.

Future improvements may include:

- Reconstruction of individual detector modules.
- More detailed detector components.
- Improved visualization and camera controls.
- Particle tracking and hit visualization.
- Additional geometry validation.
