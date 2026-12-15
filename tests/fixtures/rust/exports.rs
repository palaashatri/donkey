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
    }
}

pub fn generic<T: Copy>(x: T) -> T {
    x
}

pub fn call_generic() -> i32 {
    generic::<i32>(41) + inner::Widget { v: 1 }.method(0)
}
