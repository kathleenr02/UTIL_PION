import pandas as pd
import os

# Big CSV containing all runs
input_csv = "/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/OUTPUTS/lumi_data.csv"

# Folder containing C_1.txt, C_2.txt, LD2_1.txt, etc.
runlist_dir = "/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/src/PionLT/9-2_Lumi"

# Read full CSV
data = pd.read_csv(input_csv)

# Lists we want to split by
runlist_files = [
    "C_1.txt",
    "C_2.txt",
    "Dummy_1.txt",
    "Dummy_2.txt",
    "LD2_1.txt",
    "LD2_2.txt",
]

for filename in runlist_files:

    # Read run numbers
    with open(os.path.join(runlist_dir, filename)) as f:
        runs = [
            int(line.strip())
            for line in f
            if line.strip() and not line.startswith("#")
        ]

    # Select only those runs
    selected = data[data["run number"].isin(runs)]

    # Output name
    name = filename.replace(".txt", "")
    output = os.path.join("/group/c-pionlt/USERS/kramage/hallc_replay_lt/UTIL_PION/scripts/luminosity/OUTPUTS/Lumi9-2", f"lumi_data_{name}.csv")

    selected.to_csv(output, index=False)

    print(f"{name}: requested {len(runs)} runs, found {len(selected)} rows")
    print(f"Saved: {output}")