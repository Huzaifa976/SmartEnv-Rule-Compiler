import os
import csv
import subprocess

def run_simulation():
    # 1. Compile the C++ compiler first
    print("Compiling env_compiler...")
    build_process = subprocess.run(["g++", "-std=c++17", "compiler.cpp", "-o", "env_compiler"], capture_output=True, text=True)
    if build_process.returncode != 0:
        print("Compilation Failed!")
        print(build_process.stderr)
        return

    print("Compilation Successful! Binary 'env_compiler' ready.")

    csv_path = "CO2_Sensor_Data_2026-03-09 - Sheet1.csv"
    if not os.path.exists(csv_path):
        print(f"Dataset not found at {csv_path}")
        return

    # Rules to check
    rules = [
        {"file": "test1_temp_rule.txt", "var": "temp", "csv_col": "Temperature Value"},
        {"file": "test2_co2_rule.txt", "var": "co2", "csv_col": "CO2 Emission Value"},
        {"file": "test3_humidity_rule.txt", "var": "humidity", "csv_col": "Humidity Value"}
    ]

    print("\nReading dataset and running compiler-based simulations...")
    print("-" * 80)
    print(f"{'Timestamp':<22} | {'Rule Triggered':<25} | {'Executed Actions'}")
    print("-" * 80)

    trigger_counts = {r["file"]: 0 for r in rules}
    total_rows = 0

    with open(csv_path, mode='r', encoding='utf-8') as f:
        # Skip the first metadata row if it is empty/title
        first_line = f.readline()
        
        # Read headers
        reader = csv.DictReader(f)
        
        for row in reader:
            total_rows += 1
            date = row.get("Date")
            time = row.get("Time")
            timestamp = f"{date} {time}"

            # Run each rule
            for rule in rules:
                val_str = row.get(rule["csv_col"])
                if val_str is None:
                    continue
                
                # Clean value (e.g. remove % from humidity)
                val_str = val_str.replace("%", "").strip()
                try:
                    val = float(val_str)
                    val_param = str(val)
                except ValueError:
                    val_param = val_str

                # Run env_compiler as a subprocess
                cmd = ["./env_compiler", rule["file"], rule["var"], val_param]
                proc = subprocess.run(cmd, capture_output=True, text=True)
                
                if proc.returncode != 0:
                    output = proc.stdout + proc.stderr
                    if "SIMULATION INPUT ERROR" in output or "ERROR" in output:
                        print(f"\n\033[1;31m[ALERT] Data Error at {timestamp} for sensor '{rule['var']}':\033[0m")
                        print(output.strip())
                        print("-" * 80)
                else:
                    output = proc.stdout
                    # Check if actions were triggered
                    if "Actions Triggered:" in output:
                        trigger_counts[rule["file"]] += 1
                        
                        # Extract the triggered actions from the output
                        actions = []
                        lines = output.split("\n")
                        capture = False
                        for line in lines:
                            if "Actions Triggered:" in line:
                                capture = True
                                continue
                            if capture:
                                if line.strip().startswith("➡️"):
                                    actions.append(line.replace("➡️", "").strip())
                                elif "===" in line or not line.strip():
                                    break
                                    
                        actions_str = ", ".join(actions)
                        rule_name = ""
                        for line in lines:
                            if line.startswith("Rule Checked:"):
                                rule_name = line.split(":", 1)[1].strip().replace('"', '')
                                break
                        
                        print(f"{timestamp:<22} | {rule_name:<25} | {actions_str}")

    print("-" * 80)
    print(f"Simulation completed over {total_rows} rows of sensor data.")
    print("Trigger Summaries:")
    for rule in rules:
        print(f"  - {rule['file']}: Triggered {trigger_counts[rule['file']]} times.")

if __name__ == "__main__":
    run_simulation()
