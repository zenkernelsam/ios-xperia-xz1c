// _print_rthdr @ 0x100244b74
void *__fastcall print_rthdr(void *a1, int a2)
{
  __int64 v3; // x11
  __int64 v4; // x8
  __int64 v5; // [xsp+40h] [xbp-10h]
  __int64 v6; // [xsp+48h] [xbp-8h]

  if ( a2 == 2 )
    return objc_msgSend(
             a1,
             "appendFormat:",
             CFSTR("%-*.*s %-*.*s %-10.10s %*.*s\n"),
             18,
             18,
             "Destination",
             18,
             18,
             "Gateway",
             "Flags",
             7,
             7,
             "Netif");
  v3 = 31;
  if ( a2 != 30 )
    v3 = 18;
  v4 = 39;
  if ( a2 != 30 )
    v4 = 18;
  return objc_msgSend(
           a1,
           "appendFormat:",
           CFSTR("%-*.*s %-*.*s %-10.10s %8.8s\n"),
           v4,
           v4,
           "Destination",
           v3,
           v3,
           "Gateway",
           "Flags",
           "Netif",
           v5,
           v6);
}
