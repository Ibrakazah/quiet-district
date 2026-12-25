import sys, os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
s = open(os.path.dirname(os.path.abspath(__file__)) + '/import_textures.py').read(); exec(s[:s.index('go(SRC')] + "go(SRC + '/people', '/Game/Tex/People')")
