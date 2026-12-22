#pragma once
#import <AppKit/AppKit.h>

// Shared policy for interactive ASHEN players. Capture jobs retain their requested pixel dimensions.
struct AshenWindow {
 NSWindow *win;
 NSOpenGLContext *gl;
 NSSize last=NSZeroSize;
 NSRect previous=NSZeroRect;
 CGFloat scale=0;
 AshenWindow(NSOpenGLContext *context,int width,int height,bool interactive):gl(context){
  auto style=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable;
  if(interactive)style|=NSWindowStyleMaskResizable;
  win=[[NSWindow alloc] initWithContentRect:NSMakeRect(0,0,width,height) styleMask:style backing:NSBackingStoreBuffered defer:NO];
  if(interactive){
   NSRect r=NSScreen.mainScreen.visibleFrame;
   double ratio=std::min(r.size.width*.85/width,r.size.height*.85/height);
   win.contentMinSize=NSMakeSize(640,360);
   [win setContentSize:NSMakeSize(floor(width*ratio),floor(height*ratio))];
   win.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
   win.contentView.wantsBestResolutionOpenGLSurface=YES;
  }
  [gl setView:win.contentView];[gl makeCurrentContext];[gl update];
 }
 void show(){
  [win center];[win makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
  [win toggleFullScreen:nil];
 }
 bool shortcut(NSEvent* e){
  if(e.keyCode!=3||!(e.modifierFlags&NSEventModifierFlagControl)||!(e.modifierFlags&NSEventModifierFlagCommand))return false;
  if(e.type==NSEventTypeKeyDown&&!e.isARepeat)[win toggleFullScreen:nil];
  return true;
 }
 NSSize pixels(){
  NSView *v=win.contentView;
  NSSize size=[v convertRectToBacking:v.bounds].size;
  if(!NSEqualSizes(size,last)||!NSEqualRects(previous,win.frame)||scale!=win.backingScaleFactor){
   [gl update];last=size;previous=win.frame;scale=win.backingScaleFactor;
  }
  return size;
 }
};
// The same transform is used for drawing and hit testing a game’s design canvas.
struct AshenCanvas {
 double factor,dx,dy;
 AshenCanvas(double w,double h,double designW,double designH){
  factor=std::min(w/designW,h/designH);
  dx=(w-designW*factor)/2;dy=(h-designH*factor)/2;
 }
};
