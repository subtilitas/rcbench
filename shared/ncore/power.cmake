# The node core's pure C power policy: the cell from its divider, the
# cell's state, sleep and switch-off, and what switching off does; and the
# power of a board with a latch (the PWR key, dimming, auto off, cutoff).
list(APPEND NCORE_SRCS ncore_policy.c ncore_latch.c)
