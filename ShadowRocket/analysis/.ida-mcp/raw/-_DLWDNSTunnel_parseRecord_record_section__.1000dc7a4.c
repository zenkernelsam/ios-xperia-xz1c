// -[DLWDNSTunnel parseRecord:record:section:] @ 0x1000dc7a4 size=0xe4
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWDNSTunnel parseRecord:record:section:](DLWDNSTunnel *self, SEL a2, __ns_msg *a3, __ns_rr *a4, int a5)
{
  __int64 v5; // x19
  DLWLogger *v6; // x20
  int *v7; // x0
  __int64 v9; // [xsp+8h] [xbp-18h]

  v5 = *(_QWORD *)&a5;
  if ( !a3->_counts[a5] )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("dns tunnel ns_msg_count error => %d"), v5, v9);
      goto LABEL_7;
    }
    return 0;
  }
  if ( res_9_ns_parserr(a3, (res_9_ns_sect)a5, 0, a4) )
  {
    if ( byte_100804E10 == 1 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v7 = __error();
      -[DLWLogger log:format:](v6, "log:format:", 0, CFSTR("dns tunnel ns_parserr %d => %s"), v5, strerror(*v7));
LABEL_7:
      objc_release(v6);
      return 0;
    }
    return 0;
  }
  return 1;
}