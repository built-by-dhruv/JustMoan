from PIL import Image, ImageDraw
im=Image.new('RGBA',(1024,1024))
d=ImageDraw.Draw(im)
d.rounded_rectangle((16,16,1008,1008),radius=248,fill='#102629')
for i,(height,clr) in enumerate(zip([212,486,694,406,248],['#62e6bb','#62e6bb','#a4ffde','#b0a0ff','#c3b9ff'])):
 x=216+148*i
 d.rounded_rectangle((x-53,512-height//2,x+53,512+height//2),radius=53,fill=clr)
im=im.resize((256,256),Image.Resampling.LANCZOS)
im.save('assets/JustMoan.png')
im.save('assets/JustMoan.ico',sizes=[(i,i) for i in (16,20,24,32,40,48,64,128,256)])
