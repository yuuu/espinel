/* lwIP's netdb.h has getaddrinfo but no gai_strerror; sp_esp.c defines
   it, with the messages glibc gives. LWIP_NETDB_HAS_GAI_STRERROR is lwIP's
   switch for a gai_strerror defined outside it: lwIP declares it, and
   Spinel's lib/newlib/netdb.h declares it rather than defining one of its
   own. */
#ifndef SP_ESP_NETDB_H
#define SP_ESP_NETDB_H
#ifndef LWIP_NETDB_HAS_GAI_STRERROR
#define LWIP_NETDB_HAS_GAI_STRERROR 1
#endif
#include_next <netdb.h>
#endif
