SHELL := /bin/bash
.SHELLFLAGS := -o pipefail -c

FILECHECK ?= FileCheck

TYPECHECK_TESTS := $(wildcard typecheck/*.c)
TYPECHECK_ERR_TESTS := $(wildcard typecheck/error/*.c)
CODEGEN_TESTS := $(wildcard codegen/*.c)

TYPECHECK_TARGETS := $(addprefix run-typecheck/,$(TYPECHECK_TESTS))
TYPECHECK_ERR_TARGETS := $(addprefix run-typecheck-error/,$(TYPECHECK_ERR_TESTS))
QBE_TARGETS := $(addprefix run-qbe/,$(CODEGEN_TESTS))
LLVM_TARGETS := $(addprefix run-llvm/,$(CODEGEN_TESTS))

.PHONY: test-all test-typecheck test-qbe test-llvm

# Targets that need to be executed every time should include it as a prerequisite.
FORCE:
.PHONY: FORCE

test-all: test-typecheck test-qbe test-llvm

test-typecheck: $(TYPECHECK_TARGETS) $(TYPECHECK_ERR_TARGETS)

test-qbe: $(QBE_TARGETS)

test-llvm: $(LLVM_TARGETS)

run-typecheck/%.c: %.c FORCE
	@echo "[CHECK] $<"
	@../vitaminc --dump-ast $< | $(FILECHECK) --match-full-lines $<

run-typecheck-error/%.c: %.c FORCE
	@echo "[CHECK-ERROR] $<"
	@err_tmp="$<.err.tmp"; \
	trap 'rm -f "$$err_tmp"' EXIT; \
	../vitaminc --dump-ast $< > "$$err_tmp" 2>&1; \
	rc=$$?; \
	if [ $$rc -ne 1 ]; then \
		echo "FAIL: $< exited with $$rc (expected 1)"; \
		exit 1; \
	fi; \
	$(FILECHECK) --match-full-lines $< < "$$err_tmp"

run-qbe/%.c: %.c FORCE
	@echo "[QBE] $<"
	@../vitaminc -o $<.qbe.out $< && ./$<.qbe.out | \
		$(FILECHECK) --match-full-lines $<

run-llvm/%.c: %.c FORCE
	@echo "[LLVM] $<"
	@../vitaminc --target llvm -o $<.llvm.out $< && ./$<.llvm.out | \
		$(FILECHECK) --match-full-lines $<

clean:
	$(RM) *.s **/*.s *.out **/*.out *.ssa **/*.ssa **/*.ll **/*.err.tmp
.PHONY: clean
