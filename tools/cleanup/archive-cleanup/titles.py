import sys, subprocess, os
repo, out = sys.argv[1], sys.argv[2]
files = subprocess.run(["git","-C",repo,"ls-files","docs/archive","docs/misc"],stdout=subprocess.PIPE,check=True).stdout.decode("utf-8").splitlines()
with open(os.path.join(out,"raw_titles.tsv"),"w",encoding="utf-8",newline="\n") as fh:
    for f in files:
        blob = subprocess.run(["git","-C",repo,"show",f"HEAD:{f}"],stdout=subprocess.PIPE,check=True).stdout.decode("utf-8","replace")
        first3 = " / ".join(l.strip() for l in blob.splitlines()[:3] if l.strip())[:280]
        fh.write(f"{f}\t{first3}\n")
print("done", len(files))
