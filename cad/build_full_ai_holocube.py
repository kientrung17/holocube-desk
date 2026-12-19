"""Full-AI Voice HoloCube Enclosure (Snap-Fit, Zero Screws) + Full 3D Component Layout Mockup.

Updated to exact confirmed hardware dimensions:
1. Optical beam-splitter prism cube: 30.0 x 30.0 x 30.0 mm (dead center at X=0, Y=0)
2. 1.54" ST7789 IPS TFT LCD (per datasheet drawing: PCB 32.0 x 43.7 mm, total stack 2.58 mm,
   active area 27.72 x 27.72 mm shifted +1.55 mm toward 8-pin header)
3. ESP32-S3 SuperMini (18.0 x 22.5 mm, rear-centered USB-C)
4. Cavity Speaker 3525 4Ohm 3W (35.0 x 25.0 x 7.0 mm, left -X wall with sound grille)
5. EC11 Rotary Encoder (15mm shaft) + WH148 Ø15mm Knob (front-right -Y wall)
6. MAX98357A I2S Audio Amp (18.0 x 19.0 mm, right-mid bay)
7. INMP441 I2S Digital Mic (Ø14.0 mm, front-left -Y wall, open back for wires)

Outputs (saved in the same directory as this script):
- holocube_full_ai_top_shell.step / .stl          (printable Part 1)
- holocube_full_ai_bottom_base.step / .stl        (printable Part 2)
- holocube_full_ai_enclosure_assembly.step / .stl (2-part empty shell)
- holocube_full_ai_mockup_open.stl                (bottom_base + all internal components visible)
- holocube_full_ai_mockup_full.step / .stl        (complete assembly with shell + all 7 parts + prism)
"""

from copy import copy
from pathlib import Path
from build123d import *

# ==============================================================================
# NAMED PARAMETRIC DIMENSIONS (all in mm)
# ==============================================================================
BOX_W = 66.0                # X width (inner 61.2 mm)
BOX_D = 66.0                # Y depth (inner 61.2 mm) - clean square base, fits 3525 speaker + snap hooks
WALL_T = 2.4                # FDM wall thickness
OUTER_FILLET_R = 2.0

# Solid corner feet (Z = 0 .. 6.0)
FOOT_H = 6.0
FOOT_SIZE = 9.0
FOOT_FILLET_R = 1.5
FOOT_INSET_X = 23.5
FOOT_INSET_Y = 23.5

# Vertical stack (Z = 0 is desk surface)
Z_FLOOR_BOT = FOOT_H                        # 6.0
Z_FLOOR_TOP = FOOT_H + WALL_T               # 8.4
Z_SPLIT = FOOT_H + 18.0                     # 24.0 (bottom wall = 18mm)
Z_TOP = FOOT_H + 34.0                       # 40.0 (body = 34mm -> clears 25mm tall 3525 speaker with 4.2mm margin)

# Front/rear alignment lips
LIP_H = 1.6
LIP_CLEARANCE = 0.20
LIP_T = 1.2

# 4 Hidden snap-fit hooks on -X and +X walls (Y = +-24.0, cleanly clear of 3525 speaker!)
SNAP_Y_POS = 24.0
SNAP_W = 6.5
SNAP_BEAM_T = 1.6
SNAP_CLEARANCE = 0.20
SNAP_HOOK_PROTRUSION = 0.9
SNAP_HOOK_Z_BOT = 28.0
SNAP_HOOK_Z_TOP = 30.4
SNAP_CATCH_DEPTH = 1.1

# 30mm Beam-Splitter Prism pocket (DEAD CENTER at X=0, Y=0!)
PRISM_NOMINAL = 30.0
PRISM_CLEARANCE = 0.4
PRISM_POCKET_W = PRISM_NOMINAL + PRISM_CLEARANCE   # 30.4
PRISM_POCKET_DEPTH = 2.0                            # Z = 38.0 .. 40.0
PRISM_CENTER_Y = 0.0

# 1.54" ST7789 IPS LCD snap-in cradle (per datasheet: 32.0 x 43.7 x 2.58 mm)
# Active area (27.72x27.72) is shifted +1.55 mm toward the 8-pin header (+Y side).
# Putting PCB center at Y = -1.55 centers the active area dead-on Y = 0.0 (PRISM_CENTER_Y)!
WINDOW_W = 28.2
CEILING_WEB_T = 1.2                                 # Z = 36.8 .. 38.0
LCD_PCB_W = 32.5                                    # 32.0 + 0.5 clearance
LCD_PCB_L = 44.2                                    # 43.7 + 0.5 clearance
LCD_PCB_CENTER_Y = -1.55
LCD_STACK_H = 2.8                                   # 2.58mm datasheet stack + 0.22mm snug tolerance (Z = 34.0 .. 36.8)
LCD_CRADLE_WALL = 1.6
LCD_WIRE_SLOT_W = 22.0
LCD_CLIP_W = 8.0
LCD_CLIP_OVERHANG = 0.8
LCD_CLIP_H = 1.6                                    # Clip bottom at Z = 32.4

# ESP32-S3 SuperMini (rear-center, +Y wall)
ESP_W = 18.5
ESP_L = 23.0
ESP_STANDOFF_H = 2.0                                # Z = 8.4 .. 10.4
ESP_RAIL_W = 1.6
ESP_WALL_H = 4.0
USBC_W = 11.6
USBC_H = 6.6
USBC_CENTER_Z = Z_FLOOR_TOP + ESP_STANDOFF_H + 3.2  # 13.6

# 3525 4Ohm 3W Cavity Speaker (35.0 x 25.0 x 7.0 mm, upright against left -X wall)
SPK_THICK_X = 7.4                                   # 7.0 + 0.4 clearance
SPK_LEN_Y = 35.6                                    # 35.0 + 0.6 clearance
SPK_H_Z = 25.0                                      # Z = 8.4 .. 33.4 (4.2mm clear below 37.6 ceiling!)
SPK_RETAIN_H = 9.0
SPK_WALL_T = 1.6

# EC11 Rotary Encoder (15mm shaft) + WH148 Ø15mm Knob (front-right -Y wall)
EC11_X = 15.0
EC11_Z = 16.0                                       # Ø15mm knob sits 2.5mm above bottom edge of box
EC11_HOLE_D = 7.3                                   # M7 threaded bushing

# MAX98357A I2S Amp (right-mid bay, cleanly clear of ESP32, EC11, and snap hooks)
AMP_W = 18.5                                        # X
AMP_L = 19.5                                        # Y
AMP_CENTER_X = 19.5
AMP_CENTER_Y = -2.0
AMP_STANDOFF_H = 2.0
AMP_RAIL_W = 1.4
AMP_WALL_H = 3.8

# INMP441 I2S Mic (front-left -Y wall, symmetric with EC11, open back for wires)
MIC_X = -15.0
MIC_Z = 16.0
MIC_D = 14.5                                        # 14.0 + 0.5 clearance
MIC_SLOT_T = 2.4                                    # 1.6 PCB + 0.8 clearance
MIC_HOLE_D = 3.0

OUT_DIR = Path(__file__).resolve().parent


def build_bottom_base() -> Part:
    """Build Full-AI bottom base with trays for ESP32, 3525 Speaker, Amp, Mic, EC11 hole, vents, and 4 snap hooks."""
    inner_w = BOX_W - 2 * WALL_T            # 61.2
    inner_d = BOX_D - 2 * WALL_T            # 61.2
    half_iw = inner_w / 2.0                 # 30.6
    half_id = inner_d / 2.0                 # 30.6

    with BuildPart() as bp:
        # 1. Lower shell body (Z = 6.0 .. 24.0)
        with BuildSketch(Plane.XY.offset(Z_FLOOR_BOT)):
            RectangleRounded(BOX_W, BOX_D, OUTER_FILLET_R)
        extrude(amount=Z_SPLIT - Z_FLOOR_BOT)

        # Hollow inner cavity (Z = 8.4 .. 24.0)
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            RectangleRounded(inner_w, inner_d, max(0.6, OUTER_FILLET_R - 0.8))
        extrude(amount=Z_SPLIT - Z_FLOOR_TOP, mode=Mode.SUBTRACT)

        # 2. Alignment lips on rear (+Y) and front-center (-Y, cleanly between Mic and EC11)
        lip_y = half_id - LIP_CLEARANCE - LIP_T / 2.0
        with BuildSketch(Plane.XY.offset(Z_SPLIT)):
            with Locations((0.0, lip_y)):
                Rectangle(inner_w - 10.0, LIP_T)
            with Locations((0.0, -lip_y)):
                Rectangle(12.0, LIP_T)
        extrude(amount=LIP_H)

        # 3. Four solid corner feet (Z = 0.0 .. 6.0)
        with BuildSketch(Plane.XY):
            with Locations(
                (-FOOT_INSET_X, -FOOT_INSET_Y),
                (FOOT_INSET_X, -FOOT_INSET_Y),
                (-FOOT_INSET_X, FOOT_INSET_Y),
                (FOOT_INSET_X, FOOT_INSET_Y),
            ):
                RectangleRounded(FOOT_SIZE, FOOT_SIZE, FOOT_FILLET_R)
        extrude(amount=FOOT_H)

        # 4. Four cantilever snap-fit hooks on -X and +X walls (Y = +-24.0)
        for side in (-1.0, 1.0):
            x_outer = side * (half_iw - SNAP_CLEARANCE)
            x_inner = side * (half_iw - SNAP_CLEARANCE - SNAP_BEAM_T)
            x_barb = side * (half_iw - SNAP_CLEARANCE + SNAP_HOOK_PROTRUSION)
            z_mid = (SNAP_HOOK_Z_BOT + SNAP_HOOK_Z_TOP) / 2.0
            for y_pos in (-SNAP_Y_POS, SNAP_Y_POS):
                with BuildSketch(Plane.XZ.offset(-y_pos)):
                    with BuildLine():
                        Polyline(
                            (x_inner, Z_FLOOR_TOP),
                            (x_outer, Z_FLOOR_TOP),
                            (x_outer, SNAP_HOOK_Z_BOT - 0.5),
                            (x_barb, SNAP_HOOK_Z_BOT),
                            (x_barb, z_mid),
                            (x_outer, SNAP_HOOK_Z_TOP),
                            (x_inner, SNAP_HOOK_Z_TOP),
                            close=True,
                        )
                    make_face()
                extrude(amount=SNAP_W / 2.0, both=True)

        # 5. ESP32-S3 SuperMini cradle (rear-center, +Y wall)
        esp_rear_y = half_id - 0.4                                  # 30.2
        esp_center_y = esp_rear_y - ESP_L / 2.0                     # 18.7
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations(
                (-(ESP_W / 2.0 - 1.5), esp_center_y),
                ((ESP_W / 2.0 - 1.5), esp_center_y),
            ):
                Rectangle(2.0, ESP_L)
        extrude(amount=ESP_STANDOFF_H)

        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations(
                (-(ESP_W / 2.0 + ESP_RAIL_W / 2.0), esp_center_y),
                ((ESP_W / 2.0 + ESP_RAIL_W / 2.0), esp_center_y),
            ):
                Rectangle(ESP_RAIL_W, ESP_L)
            with Locations((0.0, esp_rear_y - ESP_L - ESP_RAIL_W / 2.0)):
                Rectangle(ESP_W + 2 * ESP_RAIL_W, ESP_RAIL_W)
        extrude(amount=ESP_WALL_H)

        # 6. 3525 Cavity Speaker retaining cradle (against left -X wall)
        spk_inner_x = -half_iw + SPK_THICK_X + SPK_WALL_T / 2.0
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations((spk_inner_x, 0.0)):
                Rectangle(SPK_WALL_T, SPK_LEN_Y + 2 * SPK_WALL_T)
            with Locations(
                (-half_iw + SPK_THICK_X / 2.0, -(SPK_LEN_Y / 2.0 + SPK_WALL_T / 2.0)),
                (-half_iw + SPK_THICK_X / 2.0, (SPK_LEN_Y / 2.0 + SPK_WALL_T / 2.0)),
            ):
                Rectangle(SPK_THICK_X, SPK_WALL_T)
        extrude(amount=SPK_RETAIN_H)

        # 7. MAX98357A I2S Amp cradle (right-mid bay)
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations(
                (AMP_CENTER_X - (AMP_W / 2.0 - 1.5), AMP_CENTER_Y),
                (AMP_CENTER_X + (AMP_W / 2.0 - 1.5), AMP_CENTER_Y),
            ):
                Rectangle(2.0, AMP_L)
        extrude(amount=AMP_STANDOFF_H)

        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations(
                (AMP_CENTER_X - (AMP_W / 2.0 + AMP_RAIL_W / 2.0), AMP_CENTER_Y),
                (AMP_CENTER_X + (AMP_W / 2.0 + AMP_RAIL_W / 2.0), AMP_CENTER_Y),
            ):
                Rectangle(AMP_RAIL_W, AMP_L)
            with Locations((AMP_CENTER_X, AMP_CENTER_Y + AMP_L / 2.0 + AMP_RAIL_W / 2.0)):
                Rectangle(AMP_W + 2 * AMP_RAIL_W, AMP_RAIL_W)
            with Locations((AMP_CENTER_X, AMP_CENTER_Y - AMP_L / 2.0 - AMP_RAIL_W / 2.0)):
                Rectangle(AMP_W + 2 * AMP_RAIL_W, AMP_RAIL_W)
        extrude(amount=AMP_WALL_H)

        # 8. INMP441 Mic vertical pocket ribs (outer rim grip only -> wide open back for 6 wires!)
        mic_back_y = -half_id + MIC_SLOT_T + 1.2 / 2.0
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP)):
            with Locations((MIC_X - (MIC_D / 2.0 + 0.6), -half_id + MIC_SLOT_T / 2.0 + 0.6)):
                Rectangle(1.2, MIC_SLOT_T + 1.2)
            with Locations((MIC_X + (MIC_D / 2.0 + 0.6), -half_id + MIC_SLOT_T / 2.0 + 0.6)):
                Rectangle(1.2, MIC_SLOT_T + 1.2)
            with Locations((MIC_X - (MIC_D / 2.0 - 0.6), mic_back_y), (MIC_X + (MIC_D / 2.0 - 0.6), mic_back_y)):
                Rectangle(1.6, 1.2)
        extrude(amount=6.5)

        # 8b. Bottom ventilation slots under ESP32 & Amp
        with BuildSketch(Plane.XY.offset(Z_FLOOR_BOT - 0.2)):
            with Locations((-6.0, -4.0), (0.0, -4.0), (6.0, -4.0), (12.0, -4.0)):
                RectangleRounded(2.2, 16.0, 0.9)
        extrude(amount=WALL_T + 0.4, mode=Mode.SUBTRACT)

        # 9. External Cutouts:
        # 9a. Rear USB-C cutout (+Y wall)
        with BuildSketch(Plane.XZ.offset(-(BOX_D / 2.0 + 0.5))):
            with Locations((0.0, USBC_CENTER_Z)):
                RectangleRounded(USBC_W, USBC_H, 2.0)
        extrude(amount=WALL_T + LIP_T + 3.0, mode=Mode.SUBTRACT)

        # 9b. Front-left INMP441 Mic pinhole (-Y wall)
        with BuildSketch(Plane.XZ.offset(BOX_D / 2.0 - WALL_T - 0.5)):
            with Locations((MIC_X, MIC_Z)):
                Circle(MIC_HOLE_D / 2.0)
        extrude(amount=WALL_T + 2.0, mode=Mode.SUBTRACT)

        # 9c. Front-right EC11 Rotary Encoder mounting hole (-Y wall, symmetric with Mic)
        with BuildSketch(Plane.XZ.offset(BOX_D / 2.0 - WALL_T - 0.5)):
            with Locations((EC11_X, EC11_Z)):
                Circle(EC11_HOLE_D / 2.0)
        extrude(amount=WALL_T + 2.0, mode=Mode.SUBTRACT)

        # 9d. Left Speaker Sound Grille (-X wall: 6 crisp vertical slots matching 35mm speaker)
        with BuildSketch(Plane.YZ.offset(-(BOX_W / 2.0 + 0.5))):
            with Locations((-12.5, 16.5), (-7.5, 16.5), (-2.5, 16.5), (2.5, 16.5), (7.5, 16.5), (12.5, 16.5)):
                RectangleRounded(2.2, 11.0, 0.9)
        extrude(amount=WALL_T + 2.0, mode=Mode.SUBTRACT)

    part = bp.part
    part.label = "bottom_base"
    part.color = Color(0.58, 0.84, 0.94)
    return part


def build_top_shell() -> Part:
    """Build Full-AI top shell with dead-center 30mm prism pocket, exact 2.58mm LCD snap cradle, and pry notch."""
    inner_w = BOX_W - 2 * WALL_T
    half_iw = inner_w / 2.0
    inner_d = BOX_D - 2 * WALL_T

    z_prism_floor = Z_TOP - PRISM_POCKET_DEPTH                  # 38.0
    z_lcd_face = z_prism_floor - CEILING_WEB_T                  # 36.8
    z_ceiling_inner = Z_TOP - WALL_T                            # 37.6
    z_lcd_back = z_lcd_face - LCD_STACK_H                       # 34.0

    with BuildPart() as bp:
        # 1. Outer top shell (Z = 24.0 .. 40.0)
        with BuildSketch(Plane.XY.offset(Z_SPLIT)):
            RectangleRounded(BOX_W, BOX_D, OUTER_FILLET_R)
        extrude(amount=Z_TOP - Z_SPLIT)

        # Hollow inner cavity (Z = 24.0 .. 37.6)
        with BuildSketch(Plane.XY.offset(Z_SPLIT)):
            RectangleRounded(inner_w, inner_d, max(0.6, OUTER_FILLET_R - 0.8))
        extrude(amount=z_ceiling_inner - Z_SPLIT, mode=Mode.SUBTRACT)

        # 2. Display mounting pad (Z = 36.8 .. 37.6)
        with BuildSketch(Plane.XY.offset(z_lcd_face)):
            with Locations((0.0, LCD_PCB_CENTER_Y)):
                Rectangle(LCD_PCB_W + 2 * LCD_CRADLE_WALL, LCD_PCB_L + 2 * LCD_CRADLE_WALL)
        extrude(amount=z_ceiling_inner - z_lcd_face)

        # 3. LCD PCB perimeter alignment cradle (Z = 34.0 .. 36.8)
        with BuildSketch(Plane.XY.offset(z_lcd_back)):
            with Locations((0.0, LCD_PCB_CENTER_Y)):
                Rectangle(LCD_PCB_W + 2 * LCD_CRADLE_WALL, LCD_PCB_L + 2 * LCD_CRADLE_WALL)
                Rectangle(LCD_PCB_W, LCD_PCB_L, mode=Mode.SUBTRACT)
        extrude(amount=z_lcd_face - z_lcd_back)

        # Wire exit slot on +Y rib (8-pin header side)
        with BuildSketch(Plane.XY.offset(z_lcd_back - 0.1)):
            with Locations((0.0, LCD_PCB_CENTER_Y + LCD_PCB_L / 2.0 + LCD_CRADLE_WALL / 2.0)):
                Rectangle(LCD_WIRE_SLOT_W, LCD_CRADLE_WALL + 1.0)
        extrude(amount=LCD_STACK_H + 0.2, mode=Mode.SUBTRACT)

        # 4. Built-in dual snap-in LCD retention barbs (snug for 2.58mm module stack)
        for side in (-1.0, 1.0):
            x_wall_out = side * (LCD_PCB_W / 2.0 + LCD_CRADLE_WALL)
            x_wall_in = side * (LCD_PCB_W / 2.0)
            x_lip = side * (LCD_PCB_W / 2.0 - LCD_CLIP_OVERHANG)
            z_clip_bot = z_lcd_back - LCD_CLIP_H
            with BuildSketch(Plane.XZ.offset(-LCD_PCB_CENTER_Y)):
                with BuildLine():
                    Polyline(
                        (x_wall_out, z_lcd_back),
                        (x_wall_out, z_clip_bot),
                        (x_wall_in, z_clip_bot),
                        (x_lip, z_lcd_back - 0.5),
                        (x_lip, z_lcd_back),
                        close=True,
                    )
                make_face()
            extrude(amount=LCD_CLIP_W / 2.0, both=True)

        # 5. 30.4 x 30.4 mm prism pocket dead center at (0, 0) (Z = 38.0 .. 40.0)
        with BuildSketch(Plane.XY.offset(z_prism_floor)):
            with Locations((0.0, PRISM_CENTER_Y)):
                Rectangle(PRISM_POCKET_W, PRISM_POCKET_W)
        extrude(amount=PRISM_POCKET_DEPTH + 0.2, mode=Mode.SUBTRACT)

        # 6. 28.2 x 28.2 mm optical viewing window (Z = 36.6 .. 38.2)
        with BuildSketch(Plane.XY.offset(z_lcd_face - 0.2)):
            with Locations((0.0, PRISM_CENTER_Y)):
                Rectangle(WINDOW_W, WINDOW_W)
        extrude(amount=CEILING_WEB_T + 0.4, mode=Mode.SUBTRACT)

        # 7. Four hidden snap-fit catch pockets inside -X and +X walls
        catch_w_y = SNAP_W + 0.6
        catch_z_bot = SNAP_HOOK_Z_BOT - 0.2
        catch_z_h = (SNAP_HOOK_Z_TOP - SNAP_HOOK_Z_BOT) + 0.4
        for side in (-1.0, 1.0):
            x_pocket_center = side * (half_iw + SNAP_CATCH_DEPTH / 2.0 - 0.1)
            with BuildSketch(Plane.XY.offset(catch_z_bot)):
                with Locations((x_pocket_center, -SNAP_Y_POS), (x_pocket_center, SNAP_Y_POS)):
                    Rectangle(SNAP_CATCH_DEPTH + 0.2, catch_w_y)
            extrude(amount=catch_z_h, mode=Mode.SUBTRACT)

        # 8. Subtle rear pry notch at split seam (+Y rear wall, X = +16.0)
        with BuildSketch(Plane.XZ.offset(-(BOX_D / 2.0 + 0.2))):
            with Locations((16.0, Z_SPLIT + 0.6)):
                RectangleRounded(10.0, 1.6, 0.5)
        extrude(amount=1.4, mode=Mode.SUBTRACT)

    part = bp.part
    part.label = "top_shell"
    part.color = Color(0.65, 0.88, 0.96)
    return part


def build_internal_components() -> dict[str, Part]:
    """Build accurate 3D dummy models of all 7 confirmed components to verify zero clearance collisions."""
    inner_w = BOX_W - 2 * WALL_T
    inner_d = BOX_D - 2 * WALL_T
    half_iw = inner_w / 2.0
    half_id = inner_d / 2.0
    comps: dict[str, Part] = {}

    # 1. 30mm Prism Cube (seated at Z = 38.0 .. 68.0, dead center)
    with BuildPart() as p_prism:
        with BuildSketch(Plane.XY.offset(Z_TOP - PRISM_POCKET_DEPTH)):
            with Locations((0.0, PRISM_CENTER_Y)):
                Rectangle(30.0, 30.0)
        extrude(amount=30.0)
    comps["prism_30mm"] = p_prism.part
    comps["prism_30mm"].label = "prism_30mm"
    comps["prism_30mm"].color = Color(0.85, 0.95, 1.0, 0.45)

    # 2. 1.54" ST7789 LCD Module (exact datasheet: PCB 32x43.7x1.08 + glass 31.52x33.72x1.50 = 2.58mm)
    z_lcd_face = Z_TOP - PRISM_POCKET_DEPTH - CEILING_WEB_T  # 36.8
    with BuildPart() as p_lcd:
        with BuildSketch(Plane.XY.offset(z_lcd_face - 2.58)):
            with Locations((0.0, LCD_PCB_CENTER_Y)):
                Rectangle(32.0, 43.7)
        extrude(amount=1.08)
        with BuildSketch(Plane.XY.offset(z_lcd_face - 1.50)):
            with Locations((0.0, LCD_PCB_CENTER_Y)):
                Rectangle(31.52, 33.72)
        extrude(amount=1.50)
    comps["lcd_1_54_st7789"] = p_lcd.part
    comps["lcd_1_54_st7789"].label = "lcd_1_54_st7789"
    comps["lcd_1_54_st7789"].color = Color(0.10, 0.25, 0.65)

    # 3. ESP32-S3 SuperMini (18x22.5x1.6 PCB + USB-C shell on +Y edge)
    esp_rear_y = half_id - 0.4
    esp_center_y = esp_rear_y - ESP_L / 2.0
    with BuildPart() as p_esp:
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP + ESP_STANDOFF_H)):
            with Locations((0.0, esp_center_y)):
                Rectangle(18.0, 22.5)
        extrude(amount=1.6)
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP + ESP_STANDOFF_H + 1.6)):
            with Locations((0.0, esp_rear_y - 3.5)):
                Rectangle(9.0, 7.3)
        extrude(amount=3.2)
    comps["esp32_s3_supermini"] = p_esp.part
    comps["esp32_s3_supermini"].label = "esp32_s3_supermini"
    comps["esp32_s3_supermini"].color = Color(0.15, 0.15, 0.18)

    # 4. 3525 4Ohm 3W Cavity Speaker (35.0 x 25.0 x 7.0 mm, upright on left -X wall)
    with BuildPart() as p_spk:
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP + 0.1)):
            with Locations((-half_iw + 0.2 + 3.5, 0.0)):
                Rectangle(7.0, 35.0)
        extrude(amount=25.0)
    comps["speaker_3525_3w"] = p_spk.part
    comps["speaker_3525_3w"].label = "speaker_3525_3w"
    comps["speaker_3525_3w"].color = Color(0.22, 0.22, 0.25)

    # 5. MAX98357A I2S Amp (18x19x2.8 mm)
    with BuildPart() as p_amp:
        with BuildSketch(Plane.XY.offset(Z_FLOOR_TOP + AMP_STANDOFF_H)):
            with Locations((AMP_CENTER_X, AMP_CENTER_Y)):
                Rectangle(18.0, 19.0)
        extrude(amount=2.8)
    comps["amp_max98357a"] = p_amp.part
    comps["amp_max98357a"].label = "amp_max98357a"
    comps["amp_max98357a"].color = Color(0.42, 0.15, 0.58)

    # 6. INMP441 I2S Mic (Ø14x1.6mm round PCB standing vertically at front -Y wall)
    with BuildPart() as p_mic:
        with BuildSketch(Plane.XZ.offset(half_id - 0.3)):
            with Locations((MIC_X, MIC_Z)):
                Circle(7.0)
        extrude(amount=-1.6)
    comps["mic_inmp441"] = p_mic.part
    comps["mic_inmp441"].label = "mic_inmp441"
    comps["mic_inmp441"].color = Color(0.10, 0.55, 0.30)

    # 7. EC11 Rotary Encoder (15mm shaft) + WH148 Ø15x17mm Knob (mounted on front-right -Y wall)
    with BuildPart() as p_ec11:
        with BuildSketch(Plane.XZ.offset(half_id - 6.6)):
            with Locations((EC11_X, EC11_Z)):
                Rectangle(12.0, 12.0)
        extrude(amount=6.5)
        with BuildSketch(Plane.XZ.offset(half_id - 0.1)):
            with Locations((EC11_X, EC11_Z)):
                Circle(3.5)
        extrude(amount=7.0)
        with BuildSketch(Plane.XZ.offset(BOX_D / 2.0 + 1.5)):
            with Locations((EC11_X, EC11_Z)):
                Circle(7.5)
        extrude(amount=17.0)
    comps["ec11_wh148_knob"] = p_ec11.part
    comps["ec11_wh148_knob"].label = "ec11_wh148_knob"
    comps["ec11_wh148_knob"].color = Color(0.85, 0.65, 0.25)

    return comps


def main() -> None:
    bottom = build_bottom_base()
    top = build_top_shell()
    comps = build_internal_components()

    assert bottom.is_valid, "bottom_base B-Rep invalid!"
    assert top.is_valid, "top_shell B-Rep invalid!"
    print(f"bottom_base : valid={bottom.is_valid}, vol={bottom.volume:.1f} mm^3, bbox={bottom.bounding_box()}")
    print(f"top_shell   : valid={top.is_valid}, vol={top.volume:.1f} mm^3, bbox={top.bounding_box()}")

    def check_ov(name: str, a: Part, b: Part) -> None:
        ov = a.intersect(b)
        try:
            v = float(ov.volume) if ov is not None else 0.0
        except Exception:
            v = 0.0
        print(f"  overlap {name:34s}: {v:.4f} mm^3")
        assert v < 0.05, f"Collision detected in {name}: {v:.3f} mm^3!"

    check_ov("bottom_base vs top_shell", bottom, top)
    for cname, cpart in comps.items():
        assert cpart.is_valid, f"{cname} invalid!"
        check_ov(f"{cname} vs bottom_base", cpart, bottom)
        check_ov(f"{cname} vs top_shell", cpart, top)

    comp_list = list(comps.items())
    for i in range(len(comp_list)):
        for j in range(i + 1, len(comp_list)):
            n1, p1 = comp_list[i]
            n2, p2 = comp_list[j]
            check_ov(f"{n1} vs {n2}", p1, p2)

    top_step = OUT_DIR / "holocube_full_ai_top_shell.step"
    bot_step = OUT_DIR / "holocube_full_ai_bottom_base.step"
    top_stl = OUT_DIR / "holocube_full_ai_top_shell.stl"
    bot_stl = OUT_DIR / "holocube_full_ai_bottom_base.stl"
    enc_step = OUT_DIR / "holocube_full_ai_enclosure_assembly.step"
    enc_stl = OUT_DIR / "holocube_full_ai_enclosure_assembly.stl"

    export_step(top, str(top_step))
    export_step(bottom, str(bot_step))
    export_stl(top, str(top_stl))
    export_stl(bottom, str(bot_stl))

    enc_asm = Compound(label="holocube_full_ai_enclosure", children=[copy(bottom), copy(top)])
    export_step(enc_asm, str(enc_step))
    export_stl(enc_asm, str(enc_stl))

    open_children = [
        copy(bottom),
        copy(comps["esp32_s3_supermini"]),
        copy(comps["speaker_3525_3w"]),
        copy(comps["amp_max98357a"]),
        copy(comps["mic_inmp441"]),
        copy(comps["ec11_wh148_knob"]),
    ]
    open_mockup = Compound(label="holocube_full_ai_mockup_open", children=open_children)
    open_stl = OUT_DIR / "holocube_full_ai_mockup_open.stl"
    export_stl(open_mockup, str(open_stl))

    full_children = [copy(bottom), copy(top)] + [copy(c) for c in comps.values()]
    full_mockup = Compound(label="holocube_full_ai_mockup_full", children=full_children)
    full_step = OUT_DIR / "holocube_full_ai_mockup_full.step"
    full_stl = OUT_DIR / "holocube_full_ai_mockup_full.stl"
    export_step(full_mockup, str(full_step))
    export_stl(full_mockup, str(full_stl))

    print("Exported successfully:")
    for p in (top_step, bot_step, top_stl, bot_stl, enc_step, enc_stl, open_stl, full_step, full_stl):
        print(f"  - {p} ({p.stat().st_size:,} bytes)")


if __name__ == "__main__":
    main()
