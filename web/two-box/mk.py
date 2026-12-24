import base64
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
open('index.html','w').write(open('page.html').read().replace('__A__',b('cudgel.wasm')).replace('__B__',b('synth.wasm')))
