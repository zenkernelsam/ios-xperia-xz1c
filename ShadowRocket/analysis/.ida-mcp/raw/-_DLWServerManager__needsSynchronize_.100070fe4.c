// -[DLWServerManager _needsSynchronize] @ 0x100070fe4
int __cdecl -[DLWServerManager _needsSynchronize](DLWServerManager *self, SEL a2)
{
  void *v3; // x21
  unsigned __int64 v4; // x20

  v3 = -[DLWServerManager serversHash0](self, "serversHash0");
  v4 = -[DLWServerManager serversHash1](self, "serversHash1");
  -[DLWServerManager _calculateServersHash](self, "_calculateServersHash");
  if ( v3 == (void *)-[DLWServerManager serversHash0](self, "serversHash0") )
    return 2 * (v4 != -[DLWServerManager serversHash1](self, "serversHash1"));
  else
    return 1;
}
