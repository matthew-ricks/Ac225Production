#include "DetectorConstruction.hh"
#include "G4Tubs.hh"
#include "G4Box.hh"
#include "G4LogicalVolume.hh"
#include "G4PVPlacement.hh"
#include "G4NistManager.hh"
#include "G4SystemOfUnits.hh"
#include "G4Material.hh"
#include "G4Element.hh"
#include "G4Isotope.hh"

DetectorConstruction::DetectorConstruction() : G4VUserDetectorConstruction() {}
DetectorConstruction::~DetectorConstruction() {}

G4VPhysicalVolume* DetectorConstruction::Construct() {
    G4NistManager* nist = G4NistManager::Instance();

    // --- Perfect vacuum (Galactic) -----------------------------------------
    G4Material* vacuum = nist->FindOrBuildMaterial("G4_Galactic");

    // --- World volume -------------------------------------------------------
    G4double world_size = 1.0 * m;
    auto* worldBox = new G4Box("World", world_size, world_size, world_size);
    auto* worldLog = new G4LogicalVolume(worldBox, vacuum, "World");
    auto* worldPhys = new G4PVPlacement(
        0, G4ThreeVector(), worldLog, "World", 0, false, 0, true);

    // --- Custom ²²⁶Ra material ------------------------------------------------
    auto* isotopeRa226 = new G4Isotope("Ra226", 88, 226, 226.02541 * g/mole);
    auto* Ra = new G4Element("Radium", "Ra", 1);
    Ra->AddIsotope(isotopeRa226, 100. * perCent);

    // Metallic radium density ~5.5 g/cm3
    auto* target_composition = new G4Material("Radium226", 5.5 * g/cm3, 1);
    target_composition->AddElement(Ra, 1);

    G4cout << "Target material: " << target_composition << G4endl;

    // --- 226Ra target geometry: 1 in dia SOLID disk, 1 mm thick ----------------
    const G4double target_radius      = (25.4 * mm) / 2.0;   // 1 inch diameter -> 12.7 mm radius
    const G4double target_thickness   = 1.0 * mm;            // 1 mm thick
    const G4double target_z_position  = (39.0 * mm) + (target_thickness / 2.0);

    // G4Tubs(innerR, outerR, halfLength, startPhi, deltaPhi)
    auto* targetTube = new G4Tubs("RaTarget",
                                  0.0 * mm,                // inner radius (solid disk)
                                  target_radius,           // outer radius
                                  target_thickness / 2.0,  // half length
                                  0.0 * deg, 360.0 * deg);

    auto* targetLog = new G4LogicalVolume(targetTube, target_composition, "RaTarget");

    new G4PVPlacement(0,
                      G4ThreeVector(0, 0, target_z_position),
                      targetLog,
                      "RaTarget",
                      worldLog,
                      false,
                      0,
                      true);

    // --- Stainless steel cylinder surrounding the interaction --------------
    // Dimensions (all are FULL dimensions unless noted):
    //   height = 368.3 mm (full), inner diameter = 1263.65 mm, outer diameter = 1276.35 mm
    // Convert to radii and half-length for G4Tubs
    const G4double cyl_inner_radius = (1263.65 * mm) / 2.0;  // 631.825 mm
    const G4double cyl_outer_radius = (1276.35 * mm) / 2.0;  // 638.175 mm
    const G4double cyl_half_height  = (368.3  * mm) / 2.0;   // 184.15 mm

    // Use NIST stainless steel
    auto* steel = nist->FindOrBuildMaterial("G4_STAINLESS-STEEL");

    // Create a hollow cylinder (shell)
    auto* steelCyl = new G4Tubs("SteelCylinder",
                                cyl_inner_radius,   // inner radius
                                cyl_outer_radius,   // outer radius
                                cyl_half_height,    // half length (z)
                                0.0 * deg, 360.0 * deg);

    auto* steelLog = new G4LogicalVolume(steelCyl, steel, "SteelCylinder");

    // Place the cylinder so that it is centered on the Be target (same z center)
    new G4PVPlacement(0,
                      G4ThreeVector(0, 0, target_z_position),
                      steelLog,
                      "SteelCylinder",
                      worldLog,
                      false,
                      0,
                      true);

    // Optional: print cylinder check values
    G4cout << "Steel cylinder: inner R = " << cyl_inner_radius/mm
           << " mm, outer R = " << cyl_outer_radius/mm
           << " mm, half-height = " << cyl_half_height/mm
           << " mm, z-center = " << target_z_position/mm << " mm" << G4endl;

    // Optional: print geometry check values
    G4cout << "Ra disk outer radius = " << target_radius/mm
           << " mm, thickness = " << target_thickness/mm << " mm" << G4endl;

    return worldPhys;
}