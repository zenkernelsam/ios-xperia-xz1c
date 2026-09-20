// -[DLWTailscaleSocket keepaliveInterval] @ 0x10013996c
unsigned __int16 __cdecl -[DLWTailscaleSocket keepaliveInterval](DLWTailscaleSocket *self, SEL a2)
{
  DLWServer *v2; // x19
  NSString *v3; // x20
  unsigned __int16 v4; // w21

  v2 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket server](self, "server"));
  v3 = objc_retainAutoreleasedReturnValue(-[DLWServer keepalive](v2, "keepalive"));
  v4 = (unsigned __int16)-[NSString intValue](v3, "intValue");
  objc_release(v3);
  objc_release(v2);
  return v4;
}
