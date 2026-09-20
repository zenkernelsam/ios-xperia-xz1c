// -[DLWTailscaleTCPConnection sendData:] @ 0x10013bc30
void __cdecl -[DLWTailscaleTCPConnection sendData:](DLWTailscaleTCPConnection *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x20

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
  if ( !v5 || -[DLWTailscaleTCPConnection closed](self, "closed") )
    goto LABEL_7;
  objc_release(v5);
  if ( v4 )
  {
    if ( -[DLWTailscaleTCPConnection ready](self, "ready") )
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection socket](self, "socket"));
      -[DLWChainSocket writeData:withTimeout:tag:](v5, "writeData:withTimeout:tag:", v4, 0, -1.0);
    }
    else
    {
      v5 = objc_retainAutoreleasedReturnValue(-[DLWTailscaleTCPConnection pendingWrites](self, "pendingWrites"));
      -[DLWChainSocket addObject:](v5, "addObject:", v4);
    }
LABEL_7:
    objc_release(v5);
  }
  objc_release(v4);
}
