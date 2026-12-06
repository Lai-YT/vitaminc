.PHONY: test-all test-typecheck test-qbe test-llvm clean

TURNT := turnt
TURNTFLAGS = --diff

# Pass -j to turnt when Make is invoked in parallel mode.
TURNTPARALLEL = $(if $(filter -j% --jobs%,$(MAKEFLAGS)),-j)

find-c-files = $(shell find $(1) -type f -name '*.c')

# NOTE: Not placing individual test targets as the dependencies so that the tests
# are not aborted if any of the individual tests fail.
test-all:
	@$(TURNT) $(call find-c-files,.) $(TURNTFLAGS) $(TURNTPARALLEL)

test-typecheck:
	@$(TURNT) $(call find-c-files,typecheck) $(TURNTFLAGS) $(TURNTPARALLEL)

test-qbe:
	@$(TURNT) $(call find-c-files,codegen) --env qbe $(TURNTFLAGS) $(TURNTPARALLEL)

test-llvm:
	@$(TURNT) $(call find-c-files,codegen) --env llvm $(TURNTFLAGS) $(TURNTPARALLEL)


clean:
	$(RM) *.s **/*.s *.out **/*.out *.ssa **/*.ssa **/*.ll
