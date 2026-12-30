#import "Palette.h"
static int hoodie;
static void dress(void){
 NSString *paths[]={@"Idle",@"Acts",@"Run",@"Leap",@"Feeling",@"Stride",@"Home"};
 for(int i=0;i<7;i++)@autoreleasepool{
  NSString *path=[[NSBundle mainBundle]pathForResource:paths[i] ofType:@"png"];
  NSBitmapImageRep *rep=hoodie?(NSBitmapImageRep*)[NSBitmapImageRep imageRepWithData:[NSData dataWithContentsOfFile:path]]:nil;
  if(rep&&![rep isPlanar]&&[rep pixelsWide]==1536&&[rep pixelsHigh]==1024&&[rep bitsPerPixel]==32&&[rep samplesPerPixel]==4&&[rep bitsPerSample]==8&&!([rep bitmapFormat]&1)&&[rep bitmapData]){
    unsigned char *data=[rep bitmapData];NSInteger pitch=[rep bytesPerRow];
    for(int f=i*6;f<i*6+6;f++){
     const int *z=atlas[f];
     for(int yy=0;yy<z[3]&&yy+z[1]<1024;yy++)for(int xx=0;xx<z[2]&&xx+z[0]<1536;xx++)
      fabric(data+pitch*(yy+z[1])+4*(xx+z[0]),f,xx*100/z[2],yy*100/z[3],hoodie);
    }
    img[i]=[[NSImage alloc]initWithSize:NSMakeSize(1536,1024)];[img[i] addRepresentation:rep];
  }else img[i]=[[NSImage alloc]initWithContentsOfFile:path];
  [img[i] setSize:NSMakeSize(1536,1024)];
 }
}
