// Illustrative source for the hand-built fixtures in this directory. This file was NOT
// compiled: the generating host has no llvm-objdump and no Mach-O Objective-C toolchain
// (see PROVENANCE.md). make_sample_objc.py lays out, by hand, the metadata this source
// would produce: two classes (Bar a subclass of Foo), instance and class methods, one
// category (Foo (Extras)), one method (Bar alias) whose imp is shared with Foo's bar:, and
// one selector (selOnly) that appears only in __objc_selrefs. The Orphan category in the
// fixtures has no source here: it stands for a category on a class the image does not list.
// The objc_msgsend_* fixtures' sender cases (a
// direct call to a stub named _objc_msgSend with each of name, bar:, baz and make
// loaded variously into the selector register) are likewise hand-encoded in the
// generator, not compiled from this file.

@interface Foo
- (void)bar:(id)arg;
- (id)name;
+ (instancetype)make;
@end

@interface Bar : Foo
- (void)baz;
- (void)alias;
@end

@interface Foo (Extras)
- (void)extraOne;
- (id)extraTwo;
+ (id)extraMake;
@end

extern void useSelOnly(id receiver);  // sends selOnly; no method above implements it here

@implementation Foo
- (void)bar:(id)arg {}
- (id)name { return nil; }
+ (instancetype)make { return nil; }
@end

@implementation Bar
- (void)baz {}
- (void)alias {}
@end

@implementation Foo (Extras)
- (void)extraOne {}
- (id)extraTwo { return nil; }
+ (id)extraMake { return nil; }
@end
