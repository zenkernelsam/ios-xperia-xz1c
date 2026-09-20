// -[DLWTcpStream close] @ 0x10017fbfc
void __cdecl -[DLWTcpStream close](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20
  unsigned int v4; // w21

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x80);
  -[DLWTcpStream cancelTimer](self, "cancelTimer");
  -[DLWScriptStream cancelPendingScriptEvaluation](self, "cancelPendingScriptEvaluation");
  -[DLWTcpStream discardPendingSocketWrites](self, "discardPendingSocketWrites");
  -[DLWBaseStream teardown:](self, "teardown:", -[DLWTcpStream pcb](self, "pcb") == 0);
  if ( !-[DLWTcpStream pcb](self, "pcb") )
    goto LABEL_5;
  if ( (-[DLWBaseStream flags](self, "flags") & 0x80000) != 0 )
  {
    -[DLWTcpStream sendUnavailableMessage](self, "sendUnavailableMessage");
  }
  else
  {
    if ( -[DLWTcpStream ackLength](self, "ackLength") )
    {
      -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
LABEL_5:
      -[DLWTcpStream dequeueStream](self, "dequeueStream");
      return;
    }
    if ( !-[DLWTcpStream remainWriteLength](self, "remainWriteLength") )
    {
      v3 = objc_retainAutoreleasedReturnValue(-[DLWTcpStream remainWriteData](self, "remainWriteData"));
      if ( -[NSMutableData length](v3, "length") )
      {
        objc_release(v3);
      }
      else
      {
        v4 = -[DLWBaseStream flags](self, "flags");
        objc_release(v3);
        if ( (v4 & 0x100000) == 0 )
          goto LABEL_5;
      }
    }
    -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 1);
  }
}
