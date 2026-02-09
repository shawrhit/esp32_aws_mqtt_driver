idf_component_register(SRCS "app_main.c" "mqtt_manager.c"
                    PRIV_REQUIRES mqtt esp_wifi nvs_flash
                    INCLUDE_DIRS "."
                    EMBED_TXTFILES certs/aws_root_ca.pem
                                   certs/client.crt
                                   certs/client.key)
