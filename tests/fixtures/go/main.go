// A minimal Go program for the G25-T1 pclntab fixture. Written for this repository.
//
// `helper` is reached only through the function value `f`, so a linker that keeps
// pclntab entries only for directly called functions would drop it; the table must
// name it. The `//go:noinline` directives keep each function a real body whose
// entry the table names.

package main

var sink int

//go:noinline
func leaf(x int) int {
	return x*3 + 1
}

//go:noinline
func helper(x int) int {
	return leaf(x) + 2
}

//go:noinline
func add(a int, b int) int {
	return a + b
}

func main() {
	f := helper
	sink = f(40) + add(1, 2)
	println(sink)
}
