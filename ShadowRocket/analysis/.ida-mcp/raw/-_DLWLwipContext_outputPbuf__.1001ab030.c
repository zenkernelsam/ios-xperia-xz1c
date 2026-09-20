// -[DLWLwipContext outputPbuf:] @ 0x1001ab030
char __cdecl -[DLWLwipContext outputPbuf:](DLWLwipContext *self, SEL a2, pbuf *a3)
{
  DLWLwipContextDelegate *v5; // x19
  NSMutableData *v6; // x21
  char v7; // w20

  v5 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext outputDelegate](self, "outputDelegate"));
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithPbuf:](&OBJC_CLASS___NSMutableData, "dataWithPbuf:", a3));
    if ( v6 )
    {
      -[DLWLwipContext recordOutputTCPFlowIfNeeded:](self, "recordOutputTCPFlowIfNeeded:", v6);
      -[DLWLwipContextDelegate lwipContext:outputPacket:](v5, "lwipContext:outputPacket:", self, v6);
      v7 = 0;
    }
    else
    {
      v7 = -1;
    }
    objc_release(v6);
  }
  else
  {
    v7 = -12;
  }
  objc_release(v5);
  return v7;
}
