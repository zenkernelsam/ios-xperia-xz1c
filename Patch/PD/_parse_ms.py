from bs4 import BeautifulSoup
with open(r"D:\Desktop\Patch\Patch\PD\_ms_set_power.html", "r", encoding="utf-8") as f:
    soup = BeautifulSoup(f.read(), "html.parser")
text = soup.get_text("\n")
lines = [l.strip() for l in text.splitlines() if l.strip()]
for i,l in enumerate(lines):
    if "UCSI_SET_POWER_LEVEL_COMMAND" in l or "USBPD" in l or "MaxPower" in l or "Current" in l:
        print("\n".join(lines[max(0,i-3):i+12]))
        print("----")
