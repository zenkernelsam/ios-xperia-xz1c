// -[DLWPolicyFeedback success] @ 0x1000a11b8
void __cdecl -[DLWPolicyFeedback success](DLWPolicyFeedback *self, SEL a2)
{
  DLWServer *server; // x0
  DLWNetworkUsage *v4; // x19

  server = self->_server;
  if ( server || self->_group )
  {
    -[DLWServer setFails:](server, "setFails:", 0);
    v4 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
    -[DLWNetworkUsage success](v4, "success");
    objc_release(v4);
  }
}
