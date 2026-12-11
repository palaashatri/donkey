// Own-source Rust crate for the G25-T2 demangling corpus (see PROVENANCE.md).
// Nested modules, inherent and trait impls, generic functions and types,
// closures, trait objects, function-pointer types, const generics and
// Unicode identifiers, so both the legacy and the v0 manglings carry a
// defined symbol for each construct. `root` instantiates the generics.

pub fn plain(x: i32) -> i32 {
    x + 1
}

pub mod inner {
    pub fn nested(y: u64) -> u64 {
        y * 2
    }

    pub struct Widget {
        pub v: i32,
    }

    impl Widget {
        pub fn method(&self, a: i32) -> i32 {
            self.v + a
        }
        pub fn new(v: i32) -> Self {
            Widget { v }
        }
    }

    pub trait Greeter {
        fn greet(&self) -> i32;
        fn greet_twice(&self) -> i32 {
            self.greet() * 2
        }
    }

    impl Greeter for Widget {
        fn greet(&self) -> i32 {
            self.v
        }
    }
}

pub fn generic<T>(x: T) -> usize {
    let _ = &x;
    core::mem::size_of::<T>()
}

pub fn apply<F: Fn(i32) -> i32>(f: F) -> i32 {
    f(3)
}

pub fn with_closure() -> i32 {
    let f = |a: i32| a + 3;
    f(4) + apply(|a| a * 2)
}

pub async fn async_hello(x: i32) -> i32 {
    let g = |a: i32| a - 1;
    g(x)
}

pub fn with_static() -> i32 {
    static COUNTER: i32 = 41;
    COUNTER + 1
}

pub struct GenericBox<T> {
    pub inner: T,
}

impl<T: Clone> GenericBox<T> {
    pub fn get(&self) -> T {
        self.inner.clone()
    }
}

pub struct Ref<'a, T> {
    pub r: &'a T,
}

impl<'a, T: Clone> Ref<'a, T> {
    pub fn get(&self) -> T {
        self.r.clone()
    }
}

pub trait Adder {
    fn add(&self, o: i32) -> i32;
}

impl Adder for i32 {
    fn add(&self, o: i32) -> i32 {
        *self + o
    }
}

pub const fn const_generic<const N: usize>() -> usize {
    N
}

pub const fn bool_generic<const B: bool>() -> bool {
    B
}

pub const fn char_generic<const C: char>() -> char {
    C
}

pub const fn neg_generic<const N: i32>() -> i32 {
    N
}

extern "C" fn extfn(x: i32) -> i32 {
    x
}

pub fn café() -> i32 {
    1
}

pub mod gödel {
    pub fn føø() -> i32 {
        3
    }
    pub fn nested_escher() -> i32 {
        2
    }
}

pub fn root() -> usize {
    let mut s = 0usize;
    s += generic::<i32>(1);
    s += generic::<&str>("hi");
    s += generic::<Vec<u8>>(vec![1]);
    s += generic::<(i32, u8)>((1, 2));
    s += generic::<(i32,)>((1,));
    s += generic::<()>(());
    s += generic::<[i32; 3]>([1, 2, 3]);
    s += generic::<&[i32]>(&[1]);
    s += generic::<&mut i32>(&mut 1);
    s += generic::<*const i32>(core::ptr::null());
    s += generic::<*mut i32>(core::ptr::null_mut());
    s += generic::<fn(i32) -> i32>(|x| x);
    let ufn: unsafe fn(i32) = unsafe { core::mem::transmute_copy(&1i32) };
    s += generic::<unsafe fn(i32)>(ufn);
    let efn: extern "C" fn(i32) -> i32 = extfn;
    s += generic::<extern "C" fn(i32) -> i32>(efn);
    let vfn: extern "C" fn(i32, ...) -> i32 =
        unsafe { core::mem::transmute_copy(&1usize) };
    s += generic::<extern "C" fn(i32, ...) -> i32>(vfn);
    let hrtb: for<'a> fn(&'a i32) -> &'a i32 = |x| x;
    s += generic::<for<'a> fn(&'a i32) -> &'a i32>(hrtb);
    let hrtb2: for<'a, 'b> fn(&'a i32, &'b i32) -> &'a i32 = |x, _| x;
    s += generic::<for<'a, 'b> fn(&'a i32, &'b i32) -> &'a i32>(hrtb2);
    let hrtb3: for<'a> fn(Ref<'a, i32>) -> &'a i32 = |r| r.r;
    s += generic::<for<'a> fn(Ref<'a, i32>) -> &'a i32>(hrtb3);
    s += generic::<usize>(3);
    let b = GenericBox { inner: 41i32 };
    s += b.get() as usize;
    let w = inner::Widget::new(10);
    s += w.method(1) as usize + inner::Greeter::greet(&w) as usize;
    s += inner::Greeter::greet_twice(&w) as usize;
    s += 5i32.add(2) as usize;
    s += const_generic::<7>();
    s += bool_generic::<true>() as usize;
    s += char_generic::<'a'>() as usize;
    s += char_generic::<'\n'>() as usize;
    s += char_generic::<'\''>() as usize;
    s += neg_generic::<-3>() as usize;
    let r = Ref { r: &9i32 };
    s += r.get() as usize;
    let boxed: Box<dyn inner::Greeter> = Box::new(inner::Widget { v: 2 });
    s += boxed.greet() as usize;
    s += generic::<Box<dyn inner::Greeter + Send>>(Box::new(inner::Widget { v: 1 }));
    s += generic::<Box<dyn inner::Greeter + 'static>>(Box::new(inner::Widget { v: 1 }));
    let it: Box<dyn Iterator<Item = i32>> = Box::new(vec![1, 2].into_iter());
    s += generic::<Box<dyn Iterator<Item = i32>>>(it);
    s += generic::<Box<dyn Fn(&i32) -> i32>>(Box::new(|x: &i32| *x));
    s += café() as usize + gödel::føø() as usize + gödel::nested_escher() as usize;
    s += with_static() as usize;
    s
}
