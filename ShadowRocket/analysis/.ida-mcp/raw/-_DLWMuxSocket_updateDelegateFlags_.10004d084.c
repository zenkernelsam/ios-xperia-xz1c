// -[DLWMuxSocket updateDelegateFlags] @ 0x10004d084
void __cdecl -[DLWMuxSocket updateDelegateFlags](DLWMuxSocket *self, SEL a2)
{
  id WeakRetained; // x20
  id v4; // x20
  id v5; // x20
  char v6; // w9
  id v7; // x20
  char v8; // w9
  id v9; // x20
  char v10; // w9
  id v11; // x20
  char v12; // w9
  id v13; // x20
  char v14; // w9
  id v15; // x20
  char v16; // w9
  id v17; // x20
  char v18; // w9

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v4 = objc_loadWeakRetained((id *)&self->delegate);
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xFE
                                   | objc_opt_respondsToSelector(v4, "muxSocket:didConnectToHost:port:") & 1;
    objc_release(v4);
    v5 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v5, "muxSocket:didReadData:withTag:") & 1) != 0 )
      v6 = 2;
    else
      v6 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xFD | v6;
    objc_release(v5);
    v7 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v7, "muxSocket:didReadPartialDataOfLength:tag:") & 1) != 0 )
      v8 = 4;
    else
      v8 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xFB | v8;
    objc_release(v7);
    v9 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v9, "muxSocket:didWriteDataWithTag:") & 1) != 0 )
      v10 = 8;
    else
      v10 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xF7 | v10;
    objc_release(v9);
    v11 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v11, "muxSocket:didWritePartialDataOfLength:tag:") & 1) != 0 )
      v12 = 16;
    else
      v12 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xEF | v12;
    objc_release(v11);
    v13 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v13, "muxSocket:shouldTimeoutReadWithTag:elapsed:bytesDone:") & 1) != 0 )
      v14 = 32;
    else
      v14 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xDF | v14;
    objc_release(v13);
    v15 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v15, "muxSocket:shouldTimeoutWriteWithTag:elapsed:bytesDone:") & 1) != 0 )
      v16 = 64;
    else
      v16 = 0;
    *(_BYTE *)&self->delegateFlags = *(_BYTE *)&self->delegateFlags & 0xBF | v16;
    objc_release(v15);
    v17 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (objc_opt_respondsToSelector(v17, "muxSocketDidDisconnect:withError:") & 1) != 0 )
      v18 = 0x80;
    else
      v18 = 0;
    *(_BYTE *)&self->delegateFlags = v18 & 0x80 | *(_BYTE *)&self->delegateFlags & 0x7F;
    objc_release(v17);
  }
  else
  {
    *(_BYTE *)&self->delegateFlags = 0;
  }
}
