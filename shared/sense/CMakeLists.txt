# Parts on an I2C (Inter-Integrated Circuit) bus: the INA228 current monitor
# in the ESC (electronic speed controller) power path, the INA3221 on the
# servo rail, and the AS5600 magnetic angle sensor on a servo's output
# shaft.  Register codecs, drivers and the sampling schedule in pure C,
# talking through a read and a write callback, so the host suite runs them
# against a fake that answers as each part does.  The schedule's move
# capture judges moves by servo_move's rules.  sense_svc.c is what the
# IOmcu's core 1 runs each 1ms tick: the schedule driven by core 0's
# orders, and a snapshot of what it read.  Both images compile them,
# through shared/outputs, whose SENSE page validates an INA228 set-up with
# ina228_calibrate() and publishes the snapshot; the IOmcu runs them.
#
# sense_trace_feed.c (core 1's feed) and sense_trace.c (core 0's side) turn
# CH1's 1ms samples into text lines for a debug build of the IOmcu
# (its SENSE_TRACE option).  The panel does not compile them; an IOmcu
# image built without the option does not link them.
#
# sense_txq.c is the sensor bus's wire on the I2C transaction queue
# (protocols/i2c_txq), the IOmcu's and the host suite's; the panel does
# not compile it.
#
# ina228_board.c names the INA228 boards and their values, for the panel's
# rows and a node's screen; the IOmcu reads the values alone.
#
# tmp1075.c is the TMP1075 temperature sensor's codec, the display node's
# (firmware/node/components/ina228) and the host suite's.
#
# adxl345.c is the ADXL345 accelerometer's codec, the balance node's
# (firmware/node/components/adxl345) and the host suite's.
#
# qmi8658.c is the QMI8658 IMU's register codec and accelerometer FIFO
# parse, for the ANGLE role of the Waveshare 1.85 node; the host suite
# builds it, and so does the 1.85 node (firmware/node/components/ina228).
#
# tca9554.c is the TCA9554 I/O expander's register codec, the 1.85 node's
# (firmware/node/components/ina228 compiles it) and the host suite's.
set(SRCS sense_bus.c ina228.c ina228_board.c ina3221.c as5600.c sense_sched.c sense_sched_cap.c
         sense_i3221_cfg.c sense_svc.c)

if(ESP_PLATFORM)
    idf_component_register(SRCS ${SRCS} INCLUDE_DIRS include REQUIRES servo)
else()
    add_library(rcbench_sense STATIC ${SRCS} sense_trace_feed.c sense_trace.c
                sense_txq.c tmp1075.c adxl345.c qmi8658.c tca9554.c)
    target_include_directories(rcbench_sense PUBLIC include)
    target_link_libraries(rcbench_sense PUBLIC rcbench_servo rcbench_i2c_txq)
endif()
