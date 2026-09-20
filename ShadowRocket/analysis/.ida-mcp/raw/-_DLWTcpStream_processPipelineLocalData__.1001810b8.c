// -[DLWTcpStream processPipelineLocalData:] @ 0x1001810b8
void __cdecl -[DLWTcpStream processPipelineLocalData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWHTTPParser *v5; // x22
  void *v6; // x21
  DLWHTTPParser *v7; // x21

  v4 = objc_retain(a3);
  if ( (-[DLWBaseStream flags](self, "flags") & 0x10) != 0 )
    goto LABEL_10;
  if ( (~-[DLWBaseStream flags](self, "flags") & 0x1048) != 0 )
  {
    if ( !self->mitmSSLRef && (-[DLWBaseStream flags](self, "flags") & 4) != 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
      -[DLWHTTPParser parseData:](v7, "parseData:", v4);
      objc_release(v7);
    }
    goto LABEL_10;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  v6 = -[DLWHTTPParser parseData:](v5, "parseData:", v4);
  objc_release(v5);
  if ( -[DLWTcpStream pipeline](self, "pipeline") == 1 || v6 != objc_msgSend(v4, "length") )
  {
LABEL_10:
    -[DLWTcpStream processLocalData:](self, "processLocalData:", v4);
    goto LABEL_11;
  }
  if ( (-[DLWBaseStream flags](self, "flags") & 4) != 0 )
  {
    -[DLWTcpStream setPipeline:](self, "setPipeline:", 1);
    -[DLWTcpStream parsePipelineRequestWithData:](self, "parsePipelineRequestWithData:", v4);
  }
  else
  {
    -[DLWScriptStream appendPendingData:](self, "appendPendingData:", v4);
    -[DLWTcpStream ackTcpRecved:](self, "ackTcpRecved:", 0);
  }
LABEL_11:
  objc_release(v4);
}
