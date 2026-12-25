import os, subprocess
print("CPU cores:", os.cpu_count())
for cmd in ["lscpu | grep -E 'Model name|CPU\\(s\\):'", "free -h", "df -h /content", "g++ --version | head -n 1"]:
    print("===", cmd)
    print(subprocess.check_output(cmd, shell=True, text=True).strip())
