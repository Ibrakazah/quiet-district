// Тестовые запуски без захвата экрана: приложение не активируется, не появляется в Dock, окно лежит позади остальных.
#import <AppKit/AppKit.h>
#import <objc/runtime.h>
static void nop(id s, SEL c) {}
static void nopB(id s, SEL c, BOOL b) {}
static BOOL (*setPolicy)(id, SEL, NSInteger);
static BOOL policy(id s, SEL c, NSInteger p) { return setPolicy(s, c, NSApplicationActivationPolicyAccessory); }
// окно полностью прозрачно, не ловит мышь и не видно в Mission Control; рисует при этом как обычно
static void hide(NSWindow *w) { [w setAlphaValue:0.0]; [w setIgnoresMouseEvents:YES]; [w setHasShadow:NO]; [w setCollectionBehavior:NSWindowCollectionBehaviorStationary | NSWindowCollectionBehaviorIgnoresCycle | NSWindowCollectionBehaviorCanJoinAllSpaces]; }
static void back(id s, SEL c, id o) { hide(s); [(NSWindow *)s orderBack:nil]; }
static NSUInteger seen(id s, SEL c) { return NSWindowOcclusionStateVisible; }
static NSRect whole(id s, SEL c, NSRect r, NSScreen *k) { return r; }
static void rep(Class k, SEL s, IMP f) { Method m = class_getInstanceMethod(k, s); if (m) method_setImplementation(m, f); }
static OSStatus noTransform(const ProcessSerialNumber *p, UInt32 t) { return 0; }
__attribute__((used, section("__DATA,__interpose"))) static struct { const void *a, *b; } ip = { noTransform, TransformProcessType };
__attribute__((constructor)) static void init(void) {
  [(NSMutableDictionary *)[[NSBundle mainBundle] infoDictionary] setObject:@"1" forKey:@"LSUIElement"];
  ProcessSerialNumber me = {0, kCurrentProcess}; TransformProcessType(&me, kProcessTransformToUIElementApplication);
  static id act; act = [[[NSProcessInfo processInfo] beginActivityWithOptions:NSActivityUserInitiated | NSActivityLatencyCritical reason:@"test"] retain];
  Class a = [NSApplication class];
  setPolicy = (void *)method_getImplementation(class_getInstanceMethod(a, @selector(setActivationPolicy:)));
  rep(a, @selector(setActivationPolicy:), (IMP)policy);
  rep(a, @selector(activateIgnoringOtherApps:), (IMP)nopB);
  rep(a, @selector(activate), (IMP)nop);
  rep([NSRunningApplication class], @selector(activateWithOptions:), (IMP)nopB);
  rep([NSWindow class], @selector(makeKeyAndOrderFront:), (IMP)back);
  rep([NSWindow class], @selector(orderFront:), (IMP)back);
  rep([NSWindow class], @selector(orderFrontRegardless), (IMP)nop);
  rep([NSWindow class], @selector(occlusionState), (IMP)seen);
  rep([NSWindow class], @selector(constrainFrameRect:toScreen:), (IMP)whole);
}
