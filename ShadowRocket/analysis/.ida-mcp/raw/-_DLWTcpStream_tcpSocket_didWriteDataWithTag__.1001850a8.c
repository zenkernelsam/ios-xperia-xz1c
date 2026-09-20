// -[DLWTcpStream tcpSocket:didWriteDataWithTag:] @ 0x1001850a8
void __cdecl -[DLWTcpStream tcpSocket:didWriteDataWithTag:](DLWTcpStream *self, SEL a2, id a3, signed __int64 a4)
{
  unsigned __int8 v6; // w0
  unsigned __int64 v7; // x21
  unsigned __int64 v8; // x0

  v6 = (unsigned __int8)-[DLWBaseStream flags](self, "flags", a3);
  if ( a4 >= 1 && (v6 & 0x80) == 0 && -[DLWTcpStream writeGeneration](self, "writeGeneration") == HIDWORD(a4) )
  {
    a4 = (unsigned int)a4;
    if ( (_DWORD)a4 )
    {
      if ( (unsigned int)a4 <= -[DLWTcpStream pendingLength](self, "pendingLength") )
      {
        if ( -[DLWTcpStream pcb](self, "pcb") )
        {
          -[DLWScriptStream setLastActive:](self, "setLastActive:", CFAbsoluteTimeGetCurrent());
          -[DLWTcpStream setPendingLength:](
            self,
            "setPendingLength:",
            (char *)-[DLWTcpStream pendingLength](self, "pendingLength") - (unsigned int)a4);
          if ( (-[DLWBaseStream flags](self, "flags") & 0x20000000) != 0 )
          {
            v7 = -[DLWTcpStream ackLength](self, "ackLength");
            v8 = -[DLWTcpStream deferredAckLength](self, "deferredAckLength");
            if ( (unsigned int)a4 >= v7 - v8 )
              a4 = v7 - v8;
            -[DLWTcpStream setDeferredAckLength:](
              self,
              "setDeferredAckLength:",
              (char *)-[DLWTcpStream deferredAckLength](self, "deferredAckLength") + a4);
          }
          else
          {
            -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", (unsigned int)a4);
          }
          -[DLWTcpStream readSocketData](self, "readSocketData");
        }
        else
        {
          -[DLWTcpStream close](self, "close");
        }
      }
    }
  }
}
