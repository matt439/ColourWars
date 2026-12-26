// Symmetry report (ED#25): the blockout summary's symmetry line pairs objects
// under the ED#24 mirror rule and splits scoring area at the out_of_bounds
// centre. Press Tower has no unmatched spawns or collision objects (its
// lone brush pot is art, listed apart) and equal halves; a
// deliberately unmatched copy is reported; the Ferry Trial's paint ferries
// are listed as authored. It reports only and decides no stage's fairness.
#include "scripts/probes/level_editor/fixtures.h"
#include "editor/blockout_aids.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace level_editor_acceptance
{
    namespace
    {
        bool close(double a, double b) { return std::abs(a - b) <= 1e-6 * std::max(1.0, std::abs(a) + std::abs(b)); }

        std::string labels(const std::vector<Entry>& entries)
        {
            std::string text;
            for (const Entry& entry : entries) text += (text.empty() ? "" : ", ") + entry.label;
            return text.empty() ? "none" : text;
        }

        struct Reading
        {
            LevelDocument::SymmetryReport report;
            SideScoring sides;
            double total = 0.0;
            std::string line;
        };

        Reading read(const LevelDocument& document, const BlockoutTuning& tuning)
        {
            const auto faces = scoring_faces(document, tuning);
            Reading reading{ document.symmetry(),
                side_scoring_areas(faces, document.rectangle(Entry{ EntryKind::bounds, 0, "" })),
                scoring_area(faces), symmetry_summary(document, faces) };
            require(close(reading.sides.left + reading.sides.right, reading.total),
                "Left and right scoring area do not add up to the total");
            return reading;
        }
    }

    void check_symmetry_report(const fs::path& repo, const fs::path& /*scratch*/)
    {
        const auto tuning_path = repo / "game/content/tuning.json";
        const auto levels = repo / "game/content/levels";
        const BlockoutTuning tuning = load_blockout_tuning(tuning_path, repo / "editor/movement-baseline.json");

        // Press Tower: every object and spawn has its partner and the halves match.
        {
            LevelDocument document(tuning_path);
            document.load(levels / "press_tower.json");
            const Reading reading = read(document, tuning);
            require(reading.report.unmatched.empty(),
                "Press Tower reports objects without a mirror partner: " + labels(reading.report.unmatched));
            require(reading.report.paint_ferries.empty(), "Press Tower reports paint ferries");
            // Its lone decorations are art and listed apart: the two distant
            // chimneys show only where a roof slope leaves sky, so they cannot
            // mirror, and the brush pot and tape roll face each other from the
            // two home roofs as two different landmarks (POL#16).
            const std::vector<std::string> lone_art{ "chimneys_1", "chimneys_2", "brush_pot", "tape_roll" };
            bool lone_art_matches = reading.report.unmatched_art.size() == lone_art.size();
            for (std::size_t index = 0; lone_art_matches && index < lone_art.size(); ++index)
                lone_art_matches = reading.report.unmatched_art[index].label == lone_art[index];
            require(lone_art_matches, "Press Tower's unpartnered art is not exactly the chimneys, brush_pot and tape_roll: " +
                labels(reading.report.unmatched_art));
            require(reading.line.find("Art without partner: chimneys_1, chimneys_2, brush_pot, tape_roll") != std::string::npos,
                "Press Tower's symmetry line does not list the chimneys, brush_pot and tape_roll as art: " + reading.line);
            require(reading.total > 0.0 && close(reading.sides.left, reading.sides.right),
                "Press Tower's left and right scoring areas differ: " + std::to_string(reading.sides.left) +
                " / " + std::to_string(reading.sides.right));
            require(reading.line.find("every play object has a mirror partner") != std::string::npos,
                "Press Tower's symmetry line does not say every play object is partnered: " + reading.line);
            std::cout << "  press_tower: " << reading.line << '\n';

            // A deliberately unmatched copy: without stair_1_b, stair_1_a is
            // alone and the left half scores more. Mirror copy restores it.
            const std::string before = document.serialize();
            document.erase(named(document, EntryKind::collision, "stair_1_b"));
            const Reading lonely = read(document, tuning);
            require(lonely.report.unmatched.size() == 1 && lonely.report.unmatched[0].label == "stair_1_a",
                "Removing stair_1_b did not leave exactly stair_1_a unmatched: " + labels(lonely.report.unmatched));
            require(lonely.sides.left > lonely.sides.right, "Removing a right-hand stair did not unbalance the halves");
            require(lonely.line.find("1 without a mirror partner: stair_1_a") != std::string::npos,
                "The symmetry line does not name the unmatched stair: " + lonely.line);
            document.mirror_copy(named(document, EntryKind::collision, "stair_1_a"));
            const Reading restored = read(document, tuning);
            require(restored.report.unmatched.empty() && close(restored.sides.left, restored.sides.right),
                "A mirror copy of stair_1_a did not restore the symmetry");
            document.undo(); document.undo();
            require(document.serialize() == before, "Undo did not return Press Tower to its source");

            // A spawn moved 10 units no longer meets its other-team partner.
            const Entry spawn = entry(document, EntryKind::spawn_a, 1);
            Rect moved = document.rectangle(spawn); moved.x += 10.0;
            document.set_rectangle(spawn, moved);
            const Reading shifted = read(document, tuning);
            require(shifted.report.unmatched.size() == 2 && shifted.report.unmatched[0].kind == EntryKind::spawn_a &&
                shifted.report.unmatched[1].kind == EntryKind::spawn_b,
                "A moved spawn and its partner were not both reported: " + labels(shifted.report.unmatched));
            document.undo();

            // A centre-straddling object splits by region: one 300 wide across
            // the centre, 100 left of it, adds twice as much top area right.
            const Rect world = document.rectangle(Entry{ EntryKind::bounds, 0, "" });
            const double centre = world.x + world.width / 2.0;
            const Reading base = read(document, tuning);
            const Entry straddle = document.add_object("StructurePaintable", { centre - 100.0, 300.0, 300.0, 40.0 });
            const Reading split = read(document, tuning);
            require(split.report.unmatched.size() == 1 && split.report.unmatched[0].index == straddle.index &&
                split.report.unmatched[0].kind == straddle.kind,
                "An off-centre straddling object was not the one unmatched object: " + labels(split.report.unmatched));
            const double added_left = split.sides.left - base.sides.left;
            const double added_right = split.sides.right - base.sides.right;
            require(added_left > 0.0 && added_right > added_left,
                "A centre-straddling object did not split its area by region");
            document.undo();
            // Centred, it is its own reflection and is partnered.
            document.add_object("StructurePaintable", { centre - 150.0, 300.0, 300.0, 40.0 });
            const Reading centred = read(document, tuning);
            require(centred.report.unmatched.empty() && close(centred.sides.left, centred.sides.right),
                "A centred object was not its own mirror partner: " + labels(centred.report.unmatched));
        }

        // The Ferry Trial: both ferries head right for Team A, which has no
        // mirror rule; they pair by path and are listed as authored.
        {
            LevelDocument document(tuning_path);
            document.load(levels / "turbulence_ferry_trial.json");
            const Reading reading = read(document, tuning);
            require(reading.report.paint_ferries.size() == 2 &&
                reading.report.paint_ferries[0].label == "ferry_a" && reading.report.paint_ferries[1].label == "ferry_b",
                "The Ferry Trial's ferries were not listed as authored: " + labels(reading.report.paint_ferries));
            for (const Entry& entry : reading.report.unmatched)
                require(entry.label.find("ferry") == std::string::npos, "A paint ferry was reported unmatched");
            require(reading.line.find("Authored: paint-drive heading (ferry_a, ferry_b)") != std::string::npos,
                "The Ferry Trial's line does not list the ferries as authored: " + reading.line);
            std::cout << "  turbulence_ferry_trial: " << reading.line << '\n';
        }

        // The Paint Lift Trial: its lifts head up and down for Team A, which
        // has no mirror rule either; they pair by path and are listed as authored.
        {
            LevelDocument document(tuning_path);
            document.load(levels / "turbulence_paint_lift_trial.json");
            const Reading reading = read(document, tuning);
            require(reading.report.paint_ferries.size() == 2 &&
                reading.report.paint_ferries[0].label == "lift_a" && reading.report.paint_ferries[1].label == "lift_b",
                "The Paint Lift Trial's lifts were not listed as authored: " + labels(reading.report.paint_ferries));
            for (const Entry& entry : reading.report.unmatched)
                require(entry.label != "lift_a" && entry.label != "lift_b", "A paint lift was reported unmatched");
            require(reading.line.find("Authored: paint-drive heading (lift_a, lift_b)") != std::string::npos,
                "The Paint Lift Trial's line does not list the lifts as authored: " + reading.line);
            std::cout << "  turbulence_paint_lift_trial: " << reading.line << '\n';
        }

        // Every shipped stage reads; the lines are printed for the record and
        // judge nothing beyond the cases above.
        for (const auto& file : fs::directory_iterator(levels))
        {
            if (file.path().extension() != ".json") continue;
            const std::string stage = file.path().stem().string();
            if (stage == "press_tower" || stage == "turbulence_ferry_trial" ||
                stage == "turbulence_paint_lift_trial") continue;
            LevelDocument document(tuning_path);
            document.load(file.path());
            std::cout << "  " << stage << ": " << read(document, tuning).line << '\n';
        }
        // Valid paintables past out_of_bounds +/- 1e6 must not be clipped out (F097).
        {
            const std::vector<ScoringFace> far_faces{
                ScoringFace{ Entry{ EntryKind::collision, 0, "far_left" },
                    Rect{ -1040000.0, -1040000.0, 200.0, 40.0 }, true, true, std::nullopt }
            };
            const SideScoring sides = side_scoring_areas(far_faces, Rect{ 0.0, 0.0, 2000.0, 1000.0 });
            const double total = scoring_area(far_faces);
            require(close(sides.left, total) && close(sides.right, 0.0) &&
                close(sides.left + sides.right, total),
                "Far paintable outside out_of_bounds +/- 1e6 was clipped by side_scoring_areas");
        }
        // CR26-006 / CR26-034: rectangle_tlbr symmetry, unknown non-ramp triangle
        // metadata, and rectangle + rectangle_tlbr precedence.
        {
            const fs::path sym_path = fs::temp_directory_path() / "cw_tlbr_symmetry.json";
            write_text(sym_path,
                R"({
  "format": 1,
  "display_name": "TLBR Symmetry",
  "icon_frame": "square_white_4",
  "sound": { "sound_bank_name": "paint_exe" },
  "spawn_locations": {
    "team_a": [{"x":100,"y":800},{"x":100,"y":800},{"x":100,"y":800},{"x":100,"y":800}],
    "team_b": [{"x":1848,"y":800},{"x":1848,"y":800},{"x":1848,"y":800},{"x":1848,"y":800}]
  },
  "level_bounds": {
    "out_of_bounds": {"x":0,"y":0,"width":2000,"height":1000},
    "camera_bounds": {"x":0,"y":0,"width":2000,"height":1000},
    "zoom_out_start_bounds": {"x":0,"y":0,"width":2000,"height":1000},
    "zoom_out_finish_bounds": {"x":0,"y":0,"width":2000,"height":1000}
  },
  "collision_objects": [
    {
      "name": "left_tlbr",
      "type": "Structure",
      "collision_type": "STRUCTURE",
      "sheet_name": "sprite_sheet_1",
      "frame_name": "square_white_4",
      "colour": "808080",
      "rectangle_tlbr": {"left":200,"top":500,"right":400,"bottom":550},
      "triangle": {"editor_hint": true}
    },
    {
      "name": "right_rect",
      "type": "Structure",
      "collision_type": "STRUCTURE",
      "sheet_name": "sprite_sheet_1",
      "frame_name": "square_white_4",
      "colour": "808080",
      "rectangle": {"x":1600,"y":500,"width":200,"height":50},
      "rectangle_tlbr": {"ignored": true},
      "triangle": {"editor_hint": true}
    }
  ],
  "non_collision_objects": []
})");
            LevelDocument doc(tuning_path);
            doc.load(sym_path);
            std::error_code ec;
            fs::remove(sym_path, ec);
            const Reading r = read(doc, tuning);
            require(r.report.unmatched.empty(),
                "rectangle_tlbr / dual-rectangle / non-ramp triangle metadata broke symmetry: " +
                labels(r.report.unmatched));
        }
        std::cout << "PASS symmetry report\n";
    }
}
