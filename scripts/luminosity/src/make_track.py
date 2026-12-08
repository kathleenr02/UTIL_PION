import pandas as pd
 
 
def make_track_files(input_file, hms_output, shms_output):
 
    df = pd.read_csv(input_file)
 
    # HMS tracked/untracked yield
    df[[
        "current",
        "rate_HMS",
        "yieldRel_HMS_track",
        "uncern_yieldRel_HMS_track",
        "yieldRel_HMS_notrack",
        "uncern_yieldRel_HMS_notrack"
    ]].to_csv(
        hms_output,
        index=False,
        header=False
    )
 
    # SHMS tracked/untracked yield
    df[[
        "current",
        "rate_SHMS",
        "yieldRel_SHMS_track",
        "uncern_yieldRel_SHMS_track",
        "yieldRel_SHMS_notrack",
        "uncern_yieldRel_SHMS_notrack"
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
    "yieldRel_HMS_track",
    "uncern_yieldRel_HMS_track",
    "yieldRel_HMS_notrack",
    "uncern_yieldRel_HMS_notrack"
]].to_csv(
    "../OUTPUTS/Lumi6-4/HMS/yield_data_Carbon_HMS_track.csv",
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
    "yieldRel_SHMS_track",
    "uncern_yieldRel_SHMS_track",
    "yieldRel_SHMS_notrack",
    "uncern_yieldRel_SHMS_notrack"
]].to_csv(
    "../OUTPUTS/Lumi6-4/SHMS/yield_data_Carbon_SHMS_track.csv",
    index=False,
    header=False
)
 
# ============================================================
# 7.9 GeV Carbon
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi7-9/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi7-9/yield_data_Carbon_HMS_track.csv",
    "../OUTPUTS/Lumi7-9/yield_data_Carbon_SHMS_track.csv"
)
 
 
# ============================================================
# 9.2 GeV Carbon - Part 1
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_HMS_track.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_Carbon_SHMS_track.csv"
)
 
 
# ============================================================
# 9.2 GeV Carbon - Part 2
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_HMS_track.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_Carbon_SHMS_track.csv"
)
 
# ============================================================
# 6.4 GeV LD2 - HMS
# ============================================================
 
df = pd.read_csv("../OUTPUTS/Lumi6-4/HMS/yield_data_LD2.csv")
 
df[[
    "current",
    "rate_HMS",
    "yieldRel_HMS_track",
    "uncern_yieldRel_HMS_track",
    "yieldRel_HMS_notrack",
    "uncern_yieldRel_HMS_notrack"
]].to_csv(
    "../OUTPUTS/Lumi6-4/HMS/yield_data_LD2_HMS_track.csv",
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
    "yieldRel_SHMS_track",
    "uncern_yieldRel_SHMS_track",
    "yieldRel_SHMS_notrack",
    "uncern_yieldRel_SHMS_notrack"
]].to_csv(
    "../OUTPUTS/Lumi6-4/SHMS/yield_data_LD2_SHMS_track.csv",
    index=False,
    header=False
)
 
 
# ============================================================
# 7.9 GeV LD2
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi7-9/yield_data_LD2.csv",
    "../OUTPUTS/Lumi7-9/yield_data_LD2_HMS_track.csv",
    "../OUTPUTS/Lumi7-9/yield_data_LD2_SHMS_track.csv"
)
 
 
# ============================================================
# 9.2 GeV LD2 - Part 1
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_HMS_track.csv",
    "../OUTPUTS/Lumi9-2/pt1/yield_data_LD2_SHMS_track.csv"
)
 
 
# ============================================================
# 9.2 GeV LD2 - Part 2
# ============================================================
 
make_track_files(
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_HMS_track.csv",
    "../OUTPUTS/Lumi9-2/pt2/yield_data_LD2_SHMS_track.csv"
)
 
 
print("Done!")
