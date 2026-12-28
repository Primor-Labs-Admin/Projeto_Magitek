cd /home/kronn/magitek/ff6/run5; python3 -c "
from PIL import Image
im=[Image.open('r%d.png'%k) for k in range(4)]; w,h=im[0].size; o=Image.new('RGB',(w*2,h*2))
for i,x in enumerate(im): o.paste(x.resize((w,h)),(w*(i%2),h*(i//2)))
o.save('q.png')"
