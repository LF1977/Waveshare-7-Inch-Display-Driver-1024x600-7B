idf_component_register(
    SRCS "IOExtension.cpp"
         "I2CBus.cpp"
    INCLUDE_DIRS "."
    REQUIRES driver
)
