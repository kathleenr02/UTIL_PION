import pandas as pd


def make_scaler_files(input_file, hms_output, shms_output):

    df = pd.read_csv(input_file)

    # HMS scaler yield
    df[[
        "current",
        "rate_HMS",
        "yieldRel_HMS_scaler",
        "uncern_yieldRel_HMS_scaler"
    ]].to_csv(
        hms_output,
        index=False,
        header=False
    )

    # SHMS scaler yield
    df[[
        "current",
        "rate_SHMS",
        "yieldRel_SHMS_scaler",
        "uncern_yieldRel_SHMS_scaler"
    ]].to_csv(
        shms_output,
        index=False,
        header=False
    )


# ============================================================
# 6.4 GeV Carbon - HMS
# ============================================================

df = pd.read_csv("../OUTPUTS/Lumi6-4/HMS/yield_data_Carbon.csv")

df[[
    "current",
    "rate_HMS",
    "yieldRel_HMS_scaler",
    "uncern_yieldRel_HMS_scaler"
]].to_csv(
    "../OUTPUTS/Lumi6-4/HMS/yield_data_Carbon_HMS_scaler.csv",
    index=False,
    header=False
)


# ============================================================
# 6.4 GeV Carbon - SHMS
# ============================================================

df = pd.read_csv("../OUTPUTS/Lumi6-4/SHMS/yield_data_Carbon.csv")

df[[
    "current",
    "rate_SHMS",
    "yieldRel_SHMS_scaler",
    "uncern_yieldRel_SHMS_scaler"
]].to_csv(
    "../OUTPUTS/Lumi6-4/SHMS/yield_data_Carbon_SHMS_scaler.csv",
    index=False,
    header=False
)

# ============================================================
# 7.9 GeV Carbon
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi7-9/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi7-9/yield_data_Carbon_HMS_scaler.csv",
    "../OUTPUTS/Lumi7-9/yield_data_Carbon_SHMS_scaler.csv"
)


# ============================================================
# 9.2 GeV Carbon - Part 1
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_HMS_scaler.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_SHMS_scaler.csv"
)


# ============================================================
# 9.2 GeV Carbon - Part 2
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_HMS_scaler.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_SHMS_scaler.csv"
)

# ============================================================
# 6.4 GeV LD2 - HMS
# ============================================================

df = pd.read_csv("../OUTPUTS/Lumi6-4/HMS/yield_data_LD2.csv")

df[[
    "current",
    "rate_HMS",
    "yieldRel_HMS_scaler",
    "uncern_yieldRel_HMS_scaler"
]].to_csv(
    "../OUTPUTS/Lumi6-4/HMS/yield_data_LD2_HMS_scaler.csv",
    index=False,
    header=False
)


# ============================================================
# 6.4 GeV LD2 - SHMS
# ============================================================

df = pd.read_csv("../OUTPUTS/Lumi6-4/SHMS/yield_data_LD2.csv")

df[[
    "current",
    "rate_SHMS",
    "yieldRel_SHMS_scaler",
    "uncern_yieldRel_SHMS_scaler"
]].to_csv(
    "../OUTPUTS/Lumi6-4/SHMS/yield_data_LD2_SHMS_scaler.csv",
    index=False,
    header=False
)


# ============================================================
# 7.9 GeV LD2
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi7-9/yield_data_LD2.csv",
    "../OUTPUTS/Lumi7-9/yield_data_LD2_HMS_scaler.csv",
    "../OUTPUTS/Lumi7-9/yield_data_LD2_SHMS_scaler.csv"
)


# ============================================================
# 9.2 GeV LD2 - Part 1
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_HMS_scaler.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_SHMS_scaler.csv"
)


# ============================================================
# 9.2 GeV LD2 - Part 2
# ============================================================

make_scaler_files(
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_HMS_scaler.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_SHMS_scaler.csv"
)


print("Done!")