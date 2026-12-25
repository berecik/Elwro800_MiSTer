#!/usr/bin/env python3
# baza.py: robi db.json dla programu aktualizacji MiSTera (Downloader) z najnowszego pliku w releases/.
# Uruchomic po dodaniu nowego wydania. Identyfikatora ID nie wolno nigdy zmienic. Starych wydan nie nadpisywac: nowa data = nowy plik.
import glob,hashlib,json,os,time
P=os.path.dirname(os.path.dirname(os.path.abspath(__file__))); ID='berecik/Elwro800_MiSTer'
n=os.path.basename(sorted(glob.glob(P+'/releases/Elwro800_*.rbf'))[-1]); d=open(P+'/releases/'+n,'rb').read()
s=open(P+'/get_elwro800_roms.sh','rb').read()
db={'v':1,'db_id':ID,'timestamp':int(time.time()),
    'files':{'_Computer/'+n:{'hash':hashlib.md5(d).hexdigest(),'size':len(d),
             'url':f'https://raw.githubusercontent.com/{ID}/main/releases/{n}','tangle':['elwro800_core']},
             'Scripts/get_elwro800_roms.sh':{'hash':hashlib.md5(s).hexdigest(),'size':len(s),
             'url':f'https://raw.githubusercontent.com/{ID}/main/get_elwro800_roms.sh'}},
    'folders':{'_Computer':{},'Scripts':{},'games':{},'games/Elwro800':{}}}
open(P+'/db.json','w').write(json.dumps(db,indent=1)+'\n'); print(n,len(d))
