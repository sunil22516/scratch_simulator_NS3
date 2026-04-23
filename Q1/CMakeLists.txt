# CMakeLists.txt for NS-3 Assignment 2, Q1
# Place this file in: ns-allinone-3.42/ns-3.42/scratch/Q1/
# Then run from ns-3.42 root: ./ns3 run scratch/Q1/Q1_part_a

build_exec(
  EXECNAME Q1_part_a
  SOURCE_FILES Q1_part_a.cc
  LIBRARIES_TO_LINK "${ns3-libs}" "${ns3-contrib-libs}"
  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/Q1
)

build_exec(
  EXECNAME Q1_part_b
  SOURCE_FILES Q1_part_b.cc
  LIBRARIES_TO_LINK "${ns3-libs}" "${ns3-contrib-libs}"
  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/Q1
)

build_exec(
  EXECNAME Q1_part_c
  SOURCE_FILES Q1_part_c.cc
  LIBRARIES_TO_LINK "${ns3-libs}" "${ns3-contrib-libs}"
  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/Q1
)

build_exec(
  EXECNAME Q1_part_d
  SOURCE_FILES Q1_part_d.cc
  LIBRARIES_TO_LINK "${ns3-libs}" "${ns3-contrib-libs}"
  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/Q1
)

build_exec(
  EXECNAME Q1_part_e
  SOURCE_FILES Q1_part_e.cc
  LIBRARIES_TO_LINK "${ns3-libs}" "${ns3-contrib-libs}"
  EXECUTABLE_DIRECTORY_PATH ${CMAKE_OUTPUT_DIRECTORY}/scratch/Q1
)
