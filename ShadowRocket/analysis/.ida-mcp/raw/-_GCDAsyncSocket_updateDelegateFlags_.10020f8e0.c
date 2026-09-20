// -[GCDAsyncSocket updateDelegateFlags] @ 0x10020f8e0
void __cdecl -[GCDAsyncSocket updateDelegateFlags](GCDAsyncSocket *self, SEL a2)
{
  id WeakRetained; // x20
  id v4; // x20
  id v5; // x20
  __int16 v6; // w9
  id v7; // x20
  __int16 v8; // w9
  id v9; // x20
  __int16 v10; // w9
  id v11; // x20
  __int16 v12; // w9
  id v13; // x20
  __int16 v14; // w9
  id v15; // x20
  __int16 v16; // w9
  id v17; // x20
  __int16 v18; // w9
  id v19; // x20
  __int16 v20; // w9
  id v21; // x20
  __int16 v22; // w9
  id v23; // x20
  __int16 v24; // w9
  id v25; // x20
  __int16 v26; // w9
  id v27; // x20
  __int16 v28; // w9
  id v29; // x20
  __int16 v30; // w9
  id v31; // x20
  __int16 v32; // w9
  id v33; // x20
  __int16 v34; // w9

  WeakRetained = objc_loadWeakRetained((id *)&self->delegate);
  objc_release(WeakRetained);
  if ( WeakRetained )
  {
    v4 = objc_loadWeakRetained((id *)&self->delegate);
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFFE
                                   | (unsigned __int16)objc_msgSend(
                                                         v4,
                                                         "respondsToSelector:",
                                                         "newSocketQueueForConnectionFromAddress:onSocket:");
    objc_release(v4);
    v5 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v5, "respondsToSelector:", "socket:didAcceptNewSocket:") )
      v6 = 2;
    else
      v6 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFFD | v6;
    objc_release(v5);
    v7 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v7, "respondsToSelector:", "socket:didConnectToHost:port:") )
      v8 = 4;
    else
      v8 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFFB | v8;
    objc_release(v7);
    v9 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v9, "respondsToSelector:", "socket:didConnectToUrl:") )
      v10 = 8;
    else
      v10 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFF7 | v10;
    objc_release(v9);
    v11 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v11, "respondsToSelector:", "socket:didReadData:withTag:") )
      v12 = 16;
    else
      v12 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFEF | v12;
    objc_release(v11);
    v13 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v13, "respondsToSelector:", "socket:didReadPartialDataOfLength:tag:") )
      v14 = 32;
    else
      v14 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFDF | v14;
    objc_release(v13);
    v15 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v15, "respondsToSelector:", "socket:didReceiveTrust:completionHandler:") )
      v16 = 64;
    else
      v16 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFFBF | v16;
    objc_release(v15);
    v17 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v17, "respondsToSelector:", "socket:didWriteDataWithTag:") )
      v18 = 128;
    else
      v18 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFF7F | v18;
    objc_release(v17);
    v19 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v19, "respondsToSelector:", "socket:didWritePartialDataOfLength:tag:") )
      v20 = 256;
    else
      v20 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFEFF | v20;
    objc_release(v19);
    v21 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v21, "respondsToSelector:", "socket:shouldTimeoutReadWithTag:elapsed:bytesDone:") )
      v22 = 512;
    else
      v22 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFDFF | v22;
    objc_release(v21);
    v23 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v23, "respondsToSelector:", "socket:shouldTimeoutWriteWithTag:elapsed:bytesDone:") )
      v24 = 1024;
    else
      v24 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xFBFF | v24;
    objc_release(v23);
    v25 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v25, "respondsToSelector:", "socketDidCloseReadStream:") )
      v26 = 2048;
    else
      v26 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xF7FF | v26;
    objc_release(v25);
    v27 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v27, "respondsToSelector:", "socketDidDisconnect:withError:") )
      v28 = 4096;
    else
      v28 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xEFFF | v28;
    objc_release(v27);
    v29 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v29, "respondsToSelector:", "socketDidSecure:") )
      v30 = 0x2000;
    else
      v30 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xDFFF | v30;
    objc_release(v29);
    v31 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v31, "respondsToSelector:", "tlsSettingsForSocket:") )
      v32 = 0x4000;
    else
      v32 = 0;
    *(_WORD *)&self->delegateFlags = *(_WORD *)&self->delegateFlags & 0xBFFF | v32;
    objc_release(v31);
    v33 = objc_loadWeakRetained((id *)&self->delegate);
    if ( (unsigned int)objc_msgSend(v33, "respondsToSelector:", "socket:lookupHost:port:completionHandler:") )
      v34 = 0x8000;
    else
      v34 = 0;
    *(_WORD *)&self->delegateFlags = v34 & 0x8000 | *(_WORD *)&self->delegateFlags & 0x7FFF;
    objc_release(v33);
  }
  else
  {
    *(_WORD *)&self->delegateFlags = 0;
  }
}
