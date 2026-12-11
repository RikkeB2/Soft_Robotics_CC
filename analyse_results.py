
import math
from pathlib import Path

import pandas as pd
import matplotlib

matplotlib.use("Agg")

import matplotlib.pyplot as plt


# ==========================================
# CONFIGURATION
# ==========================================

BASE_DIR = Path(__file__).resolve().parent
RESULTS_DIR = BASE_DIR / "results"
OUTPUT_DIR = RESULTS_DIR / "analysis"

GRASP_FILE = RESULTS_DIR / "grasp_tests.csv"
FORCE_FILE = RESULTS_DIR / "holding_force_tests.csv"

GRAVITY = 9.81

GROUP_COLUMNS = [
    "object_id",
    "object_class",
    "vacuum_used",
    "target_servo_angle_deg",
]

GRASP_COLUMNS = GROUP_COLUMNS + [
    "trial_number",
    "object_mass_g",
    "lifting_height_mm",
    "transport_distance_mm",
    "command_duration_ms",
    "response_time_s",
    "cycle_duration_s",
    "grasp_success",
    "slip_observed",
    "deformation_observed",
    "damage_observed",
]

FORCE_COLUMNS = GROUP_COLUMNS + [
    "trial_number",
    "object_mass_g",
    "gripper_mass_g",
    "maximum_holding_force_n",
    "slip_observed",
    "failure_mode",
]


# ==========================================
# DATA LOADING
# ==========================================

def load_data(file_path, required_columns):
    if not file_path.exists():
        print(f"File not found: {file_path.name}")
        return None

    if file_path.stat().st_size == 0:
        print(f"No measurements in {file_path.name}")
        return None

    try:
        data = pd.read_csv(file_path)

    except (pd.errors.EmptyDataError, pd.errors.ParserError) as error:
        print(f"Could not read {file_path.name}: {error}")
        return None

    if data.empty:
        print(f"No measurements in {file_path.name}")
        return None

    missing = set(required_columns) - set(data.columns)

    if missing:
        print(f"Missing columns in {file_path.name}:")
        print(sorted(missing))
        return None

    return data


def convert_numeric(data, columns):
    for column in columns:
        data[column] = pd.to_numeric(
            data[column],
            errors="coerce"
        )

    return data


def validate_binary(data, columns):
    for column in columns:
        invalid = ~data[column].isin([0, 1])

        if invalid.any():
            print(
                f"Warning: {invalid.sum()} invalid or "
                f"missing values in {column}."
            )

            data.loc[invalid, column] = float("nan")

    return data


# ==========================================
# FIGURE GENERATION
# ==========================================

def make_labels(data):
    labels = []

    for _, row in data.iterrows():
        if row["vacuum_used"] == 1:
            condition = "Vacuum"
        elif row["vacuum_used"] == 0:
            condition = "No vacuum"
        else:
            condition = "Unknown vacuum"

        labels.append(
            f"{row['object_id']}\n"
            f"{condition}\n"
            f"{row['target_servo_angle_deg']:g} deg"
        )

    return labels


def save_bar_chart(
    data,
    value_column,
    title,
    ylabel,
    filename,
    error_column=None,
    percentage=False
):
    plot_data = data.dropna(
        subset=[value_column]
    ).copy()

    if plot_data.empty:
        print(f"Skipping {filename}: no valid measurements.")
        return

    labels = make_labels(plot_data)
    values = plot_data[value_column]

    errors = None

    if error_column is not None:
        errors = plot_data[error_column].fillna(0)

    width = max(8, len(labels) * 1.3)

    fig, ax = plt.subplots(figsize=(width, 5))

    ax.bar(
        labels,
        values,
        yerr=errors,
        capsize=5 if errors is not None else 0,
        edgecolor="black",
        linewidth=0.7
    )

    ax.set_title(title)
    ax.set_ylabel(ylabel)
    ax.set_xlabel("Object and experimental condition")
    ax.grid(axis="y", alpha=0.25)
    ax.set_axisbelow(True)

    if percentage:
        ax.set_ylim(0, 100)
    else:
        ax.set_ylim(bottom=0)

    fig.tight_layout()

    fig.savefig(
        OUTPUT_DIR / filename,
        dpi=300,
        bbox_inches="tight"
    )

    plt.close(fig)


# ==========================================
# EXPERIMENT 1: GRASP AND REPEATABILITY
# ==========================================

def analyse_grasp_tests():
    data = load_data(GRASP_FILE, GRASP_COLUMNS)

    if data is None:
        return

    numeric_columns = [
        "vacuum_used",
        "target_servo_angle_deg",
        "trial_number",
        "object_mass_g",
        "lifting_height_mm",
        "transport_distance_mm",
        "command_duration_ms",
        "response_time_s",
        "cycle_duration_s",
        "grasp_success",
        "slip_observed",
        "deformation_observed",
        "damage_observed",
    ]

    data = convert_numeric(data, numeric_columns)

    data = validate_binary(data, [
        "vacuum_used",
        "grasp_success",
        "slip_observed",
        "deformation_observed",
        "damage_observed",
    ])

    summary = (
        data.groupby(GROUP_COLUMNS, dropna=False)
        .agg(
            number_of_trials=("trial_number", "size"),

            valid_success_trials=("grasp_success", "count"),

            successful_trials=("grasp_success", "sum"),

            success_rate_percent=("grasp_success", "mean"),

            object_mass_g=("object_mass_g", "mean"),

            planned_lifting_height_mm=("lifting_height_mm", "mean"),

            planned_transport_distance_mm=(
                "transport_distance_mm", "mean"
            ),

            mean_command_duration_ms=(
                "command_duration_ms", "mean"
            ),

            response_time_n=("response_time_s", "count"),

            mean_response_time_s=("response_time_s", "mean"),

            std_response_time_s=("response_time_s", "std"),

            cycle_duration_n=("cycle_duration_s", "count"),

            mean_cycle_duration_s=("cycle_duration_s", "mean"),

            std_cycle_duration_s=("cycle_duration_s", "std"),

            slip_rate_percent=("slip_observed", "mean"),

            deformation_rate_percent=(
                "deformation_observed", "mean"
            ),

            damage_rate_percent=("damage_observed", "mean")
        )
        .reset_index()
    )

    percentage_columns = [
        "success_rate_percent",
        "slip_rate_percent",
        "deformation_rate_percent",
        "damage_rate_percent",
    ]

    summary[percentage_columns] *= 100

    summary.to_csv(
        OUTPUT_DIR / "grasp_summary.csv",
        index=False
    )

    # Successful lifting trials
    successful = data.loc[
        data["grasp_success"] == 1
    ].copy()

    successful.to_csv(
        OUTPUT_DIR / "successful_grasp_trials.csv",
        index=False
    )

    if not successful.empty:
        maximum_mass = successful["object_mass_g"].max()

        print(
            f"Maximum successfully tested object mass: "
            f"{maximum_mass:.2f} g"
        )

    # Figures
    save_bar_chart(
        summary,
        "success_rate_percent",
        "Grasp success rate",
        "Success rate (%)",
        "grasp_success_rate.png",
        percentage=True
    )

    save_bar_chart(
        summary,
        "mean_response_time_s",
        "Gripper response time (mean +/- SD)",
        "Response time (s)",
        "response_time.png",
        error_column="std_response_time_s"
    )

    save_bar_chart(
        summary,
        "mean_cycle_duration_s",
        "Grasp cycle duration (mean +/- SD)",
        "Cycle duration (s)",
        "cycle_duration.png",
        error_column="std_cycle_duration_s"
    )

    save_bar_chart(
        summary,
        "slip_rate_percent",
        "Grasp slip rate",
        "Trials with slipping (%)",
        "slip_rate.png",
        percentage=True
    )

    save_bar_chart(
        summary,
        "deformation_rate_percent",
        "Object deformation rate",
        "Trials with deformation (%)",
        "deformation_rate.png",
        percentage=True
    )

    save_bar_chart(
        summary,
        "damage_rate_percent",
        "Object damage rate",
        "Trials with damage (%)",
        "damage_rate.png",
        percentage=True
    )

    print("\nGRASP TEST SUMMARY")
    print(summary.round(3).to_string(index=False))


# ==========================================
# EXPERIMENT 2: HOLDING FORCE
# ==========================================

def classify_force_result(value):
    text = str(value).strip().lower()

    if text.startswith("limit:"):
        return "safe_limit"

    if text.startswith("failure:"):
        return "failure"

    return "unclassified"


def analyse_holding_force_tests():
    data = load_data(FORCE_FILE, FORCE_COLUMNS)

    if data is None:
        return

    numeric_columns = [
        "vacuum_used",
        "target_servo_angle_deg",
        "trial_number",
        "object_mass_g",
        "gripper_mass_g",
        "maximum_holding_force_n",
        "slip_observed",
    ]

    data = convert_numeric(data, numeric_columns)

    data = validate_binary(data, [
        "vacuum_used",
        "slip_observed",
    ])

    # Distinguish measured failure from safe test limits.
    data["force_result_type"] = data[
        "failure_mode"
    ].apply(classify_force_result)

    # Equivalent mass corresponding to measured force.
    data["equivalent_holding_mass_g"] = (
        data["maximum_holding_force_n"]
        / GRAVITY
        * 1000
    )

    valid_mass = data["gripper_mass_g"].where(
        data["gripper_mass_g"] > 0
    )

    # Force-to-gripper-weight ratio.
    data["holding_force_to_weight_ratio"] = (
        data["maximum_holding_force_n"]
        / (valid_mass / 1000 * GRAVITY)
    )

    # Save all trials, including safe-limit measurements.
    data.to_csv(
        OUTPUT_DIR / "holding_force_processed.csv",
        index=False
    )

    # Only actual failure measurements are used
    # to estimate maximum holding force.
    failure_data = data.loc[
        (data["force_result_type"] == "failure")
        & data["maximum_holding_force_n"].notna()
    ].copy()

    safe_limit_data = data.loc[
        data["force_result_type"] == "safe_limit"
    ].copy()

    unclassified = data.loc[
        data["force_result_type"] == "unclassified"
    ].copy()

    safe_limit_data.to_csv(
        OUTPUT_DIR / "holding_force_lower_bounds.csv",
        index=False
    )

    unclassified.to_csv(
        OUTPUT_DIR / "holding_force_unclassified.csv",
        index=False
    )

    print(f"\nHolding force trials: {len(data)}")
    print(f"Valid failure measurements: {len(failure_data)}")
    print(f"Safe-limit trials: {len(safe_limit_data)}")
    print(f"Unclassified trials: {len(unclassified)}")

    if failure_data.empty:
        print("No confirmed failure-force measurements.")
        return

    summary = (
        failure_data.groupby(GROUP_COLUMNS, dropna=False)
        .agg(
            number_of_trials=(
                "maximum_holding_force_n", "count"
            ),

            mean_holding_force_n=(
                "maximum_holding_force_n", "mean"
            ),

            std_holding_force_n=(
                "maximum_holding_force_n", "std"
            ),

            maximum_holding_force_n=(
                "maximum_holding_force_n", "max"
            ),

            minimum_holding_force_n=(
                "maximum_holding_force_n", "min"
            ),

            mean_equivalent_holding_mass_g=(
                "equivalent_holding_mass_g", "mean"
            ),

            mean_holding_force_to_weight_ratio=(
                "holding_force_to_weight_ratio", "mean"
            ),

            std_holding_force_to_weight_ratio=(
                "holding_force_to_weight_ratio", "std"
            )
        )
        .reset_index()
    )

    summary.to_csv(
        OUTPUT_DIR / "holding_force_summary.csv",
        index=False
    )

    save_bar_chart(
        summary,
        "mean_holding_force_n",
        "Holding force at failure (mean +/- SD)",
        "Holding force (N)",
        "holding_force.png",
        error_column="std_holding_force_n"
    )

    save_bar_chart(
        summary,
        "mean_holding_force_to_weight_ratio",
        "Holding force to gripper weight ratio",
        "Force-to-weight ratio",
        "holding_force_to_weight_ratio.png",
        error_column="std_holding_force_to_weight_ratio"
    )

    print("\nHOLDING FORCE SUMMARY")
    print(summary.round(3).to_string(index=False))


# ==========================================
# SUCCESSFUL LIFTING RATIO
# ==========================================

def analyse_lifting_ratio():
    grasp = load_data(GRASP_FILE, GRASP_COLUMNS)
    force = load_data(FORCE_FILE, FORCE_COLUMNS)

    if grasp is None or force is None:
        return

    masses = pd.to_numeric(
        force["gripper_mass_g"],
        errors="coerce"
    ).dropna()

    masses = masses[masses > 0].unique()

    if len(masses) != 1:
        print(
            "\nLifting ratio skipped: a single consistent "
            "gripper mass is required."
        )
        return

    gripper_mass = masses[0]

    grasp = convert_numeric(grasp, [
        "grasp_success",
        "object_mass_g",
        "vacuum_used",
        "target_servo_angle_deg",
    ])

    successful = grasp.loc[
        (grasp["grasp_success"] == 1)
        & grasp["object_mass_g"].notna()
    ].copy()

    if successful.empty:
        return

    successful["gripper_mass_g"] = gripper_mass

    successful["lifting_ratio"] = (
        successful["object_mass_g"] / gripper_mass
    )

    summary = (
        successful.groupby(GROUP_COLUMNS, dropna=False)
        .agg(
            successful_trials=("lifting_ratio", "count"),

            maximum_successful_mass_g=(
                "object_mass_g", "max"
            ),

            maximum_tested_lifting_ratio=(
                "lifting_ratio", "max"
            )
        )
        .reset_index()
    )

    summary.to_csv(
        OUTPUT_DIR / "lifting_ratio_summary.csv",
        index=False
    )

    save_bar_chart(
        summary,
        "maximum_tested_lifting_ratio",
        "Successfully demonstrated lifting ratio",
        "Object mass / gripper mass",
        "lifting_ratio.png"
    )


# ==========================================
# MAIN PROGRAM
# ==========================================

def main():
    print("==============================")
    print("GRIPPER EXPERIMENTAL ANALYSIS")
    print("==============================")

    OUTPUT_DIR.mkdir(parents=True, exist_ok=True)

    analyse_grasp_tests()
    analyse_holding_force_tests()
    analyse_lifting_ratio()

    print("\nAnalysis finished.")
    print(f"Output directory: {OUTPUT_DIR}")


if __name__ == "__main__":
    main()
