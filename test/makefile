
TESTS=test_dcast_null test_destructor test_omni_cast test_heap_alloc test_virtual_destroy test_extends_macro test_alloc_delete test_extends3_insert \
      test_layout test_deep_inheritance test_empty_private test_upcast
CFLAGS=-std=c11 -Wall -Wextra -pedantic -Werror -I../CxOOP_lib -I../example $(EXTRA_CFLAGS)
OBJ_SRCS=../example/Shape.c ../example/Circle.c ../example/Sphere.c
COMPILE_FAIL=$(wildcard compile_fail/*.c)

# Tests are rebuilt on every run so that a change of CC or EXTRA_CFLAGS
# (e.g. make test CC=clang EXTRA_CFLAGS=-fsanitize=address,undefined) applies.
.PHONY: all run compile_fail portable clean $(TESTS)

# Run the tests, check the code that must not compile, then run the tests
# again with the ISO C fallback that other compilers (e.g. MSVC) use.
all: run compile_fail portable
	@echo "=== ALL CHECKS PASSED ==="

$(TESTS): %: %.c
	$(CC) $(CFLAGS) $< $(OBJ_SRCS) -o $@

run: $(TESTS)
	@echo ""
	@echo "=== Running all tests $(EXTRA_CFLAGS) ==="
	@fail=0; \
	for t in $(TESTS); do \
		echo "--- $$t ---"; \
		./$$t || fail=1; \
		echo ""; \
	done; \
	if [ $$fail -eq 0 ]; then \
		echo "=== ALL TEST SUITES PASSED ==="; \
	else \
		echo "=== SOME TEST SUITES FAILED ==="; \
		exit 1; \
	fi

# Each file must fail to compile, with an error matching its "EXPECT:" line.
compile_fail:
	@echo ""
	@echo "=== Code that must not compile ==="
	@fail=0; \
	for f in $(COMPILE_FAIL); do \
		expect=$$(sed -n 's|^/\* EXPECT: \(.*\) \*/$$|\1|p' $$f); \
		if [ -z "$$expect" ]; then \
			echo "FAIL: $$f has no EXPECT line"; fail=1; \
		elif out=$$($(CC) $(CFLAGS) -fsyntax-only $$f 2>&1); then \
			echo "FAIL: $$f compiled"; fail=1; \
		elif echo "$$out" | grep -q -- "$$expect"; then \
			echo "PASS: $$f rejected ($$expect)"; \
		else \
			echo "FAIL: $$f rejected for another reason:"; echo "$$out" | head -5; fail=1; \
		fi; \
	done; \
	exit $$fail

portable:
	@$(MAKE) --no-print-directory run EXTRA_CFLAGS="$(EXTRA_CFLAGS) -DCxOOP_PORTABLE"

clean:
	rm -f $(TESTS)
