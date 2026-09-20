// -[DLWChainTransport appendPlainData:] @ 0x10002c4dc
void __cdecl -[DLWChainTransport appendPlainData:](DLWChainTransport *self, SEL a2, id a3)
{
  id v4; // x19
  GCDAsyncReadPacket *v5; // x21
  GCDAsyncReadPacket *v6; // x0
  GCDAsyncReadPacket *v7; // x21
  GCDAsyncReadPacket *v8; // x22

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    -[DLWChainTransport dequeueReadIfNeeded](self, "dequeueReadIfNeeded");
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
    objc_release(v5);
    if ( !v5 )
    {
      -[DLWChainTransport appendBufferedData:](self, "appendBufferedData:", v4);
      goto LABEL_15;
    }
    if ( -[DLWChainTransport availableBufferedDataLength](self, "availableBufferedDataLength") )
    {
      -[DLWChainTransport appendBufferedData:](self, "appendBufferedData:", v4);
      -[DLWChainTransport fulfillReadIfPossible](self, "fulfillReadIfPossible");
      goto LABEL_15;
    }
    v6 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
    v7 = v6;
    if ( !v6->bufferOwner || v6->readLength || v6->maxLength || v6->bytesDone )
    {
      if ( !-[DLWChainTransport completeCurrentReadWithBytes:availableBytes:fromPreBuffer:](
              self,
              "completeCurrentReadWithBytes:availableBytes:fromPreBuffer:",
              objc_msgSend(objc_retainAutorelease(v4), "bytes"),
              objc_msgSend(v4, "length"),
              0) )
      {
        v8 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport currentRead](self, "currentRead"));
        -[DLWChainTransport readRawDataWithTag:](self, "readRawDataWithTag:", v8->tag);
        objc_release(v8);
        goto LABEL_14;
      }
      -[DLWChainTransport completeCurrentRead](self, "completeCurrentRead");
    }
    else
    {
      -[DLWChainTransport completeCurrentReadWithResult:](self, "completeCurrentReadWithResult:", v4);
    }
    -[DLWChainTransport fulfillReadIfPossible](self, "fulfillReadIfPossible");
LABEL_14:
    objc_release(v7);
  }
LABEL_15:
  objc_release(v4);
}
