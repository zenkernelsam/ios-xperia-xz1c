// _lwip_init @ 0x10043d834
__int64 lwip_init()
{
  __int64 v0; // x0
  __int64 v1; // x0
  __int64 v2; // x0
  __int64 v3; // x0

  v0 = mem_init();
  v1 = memp_init(v0);
  v2 = netif_init(v1);
  v3 = tcp_init(v2);
  return sys_timeouts_init(v3);
}
