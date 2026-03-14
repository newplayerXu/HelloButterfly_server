idf_component_register(SRCS "ble_spp_server_demo.c"
                    INCLUDE_DIRS "."
                    REQUIRES driver 
                             bt
                             nvs_flash
                             CRSF
                            #  MT6816_STD
                    )
