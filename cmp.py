import sqlite3, sys, json
GEN=r'C:\GXDownloader\boot_file\gen.sqlite'; OURS=r'C:\GXDownloader\boot_file\ours.sqlite'
WL=json.load(open(r'C:\GXDownloader\boot_file\worklist.json'))
mby_ours={m['ours']:m for m in WL['matched']}
def asm(db,ea=None,name=None):
    c=sqlite3.connect(db)
    if ea is not None: r=c.execute("select name,address,assembly from functions where address=?",(str(ea),)).fetchone()
    else: r=c.execute("select name,address,assembly from functions where name=?",(name,)).fetchone()
    return r
def show(oursname):
    m=mby_ours.get(oursname)
    o=asm(OURS,name=oursname)
    print("#"*70); print("FUNC:",oursname, "| ratio=",(m['ratio'] if m else "UNMATCHED"), "| heur=",(m.get('heur') if m else ""))
    if not o: print(" (ours: not found)"); return
    print("--- OURS @%s ---"%o[1]); print(o[2])
    if m:
        g=asm(GEN,ea=m['gen_ea'])
        if g: print("--- GEN @%s (%s) ---"%(g[1],g[0])); print(g[2])
for fn in sys.argv[1:]:
    show(fn)
