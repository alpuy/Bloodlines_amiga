# desensamblado de la traza: dis.py desde hasta
import pickle,sys,os
B=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','build','')
seen,_=pickle.load(open(B+'tr.pkl','rb'));lo,hi=int(sys.argv[1],16),int(sys.argv[2],16);p=None
for a in sorted(seen):
    if lo<=a<hi:
        if p is not None and p!=a:print('   ...')
        print('%05x %-9s %s'%(a,seen[a][1],seen[a][2]));p=a+seen[a][0]
