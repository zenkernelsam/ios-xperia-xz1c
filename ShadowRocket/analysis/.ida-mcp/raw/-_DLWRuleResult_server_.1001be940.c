// -[DLWRuleResult server] @ 0x1001be940
DLWServer *__cdecl -[DLWRuleResult server](DLWRuleResult *self, SEL a2)
{
  DLWRuleResult *v3; // x0
  DLWServer *server; // x0
  DLWServer *v5; // x19
  DLWServer *v6; // x20

  v3 = self->_result;
  if ( v3 )
  {
    server = objc_retainAutoreleasedReturnValue(-[DLWRuleResult server](v3, "server"));
    v5 = server;
    if ( !server )
      server = self->_server;
    v6 = objc_retain(server);
    objc_release(v5);
  }
  else
  {
    v6 = objc_retain(self->_server);
  }
  return objc_autoreleaseReturnValue(v6);
}
