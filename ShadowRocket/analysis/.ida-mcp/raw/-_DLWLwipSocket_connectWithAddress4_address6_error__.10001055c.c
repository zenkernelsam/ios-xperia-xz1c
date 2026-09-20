// -[DLWLwipSocket connectWithAddress4:address6:error:] @ 0x10001055c size=0x304
bool __cdecl -[DLWLwipSocket connectWithAddress4:address6:error:](DLWLwipSocket *self, SEL a2, id a3, id a4, id *a5)
{
  id v8; // x19
  id v9; // x20
  unsigned __int16 config; // w21
  tcp_pcb *v11; // x0
  tcp_pcb *v12; // x0
  tcp_pcb *pcb4; // x24
  tcp_pcb **p_pcb4; // x25
  tcp_pcb *pcb6; // x26
  id v16; // x23
  void *v17; // x0
  tcp_pcb *v18; // x21
  id v19; // x25
  unsigned int stateIndex; // w27
  id v21; // x0
  void *v22; // x26
  bool v23; // zf
  bool v24; // w24
  dispatch_time_t v25; // x28
  dispatch_time_t v26; // x0
  void *v27; // x8
  id v28; // x0
  NSObject *socketQueue; // [xsp+0h] [xbp-A0h]
  id *v31; // [xsp+8h] [xbp-98h]
  _QWORD block[5]; // [xsp+10h] [xbp-90h] BYREF
  id v33; // [xsp+38h] [xbp-68h]
  tcp_pcb *v34; // [xsp+40h] [xbp-60h]
  unsigned int v35; // [xsp+48h] [xbp-58h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  config = self->config;
  if ( v8 )
  {
    if ( (config & 1) == 0 && !self->pcb4 )
    {
      v11 = (tcp_pcb *)tcp_new_ip_type(0);
      self->pcb4 = v11;
      if ( v11 )
      {
        tcp_bind_netif(v11, self->netif);
        tcp_arg(self->pcb4, self);
        tcp_sent(self->pcb4, sub_100010860);
        tcp_recv(self->pcb4, sub_100010874);
        tcp_err(self->pcb4, sub_1000108B8);
        tcp_poll(self->pcb4, sub_1000108C8, 1);
      }
    }
  }
  if ( v9 )
  {
    if ( (config & 2) == 0 && !self->pcb6 )
    {
      v12 = (tcp_pcb *)tcp_new_ip_type(6);
      self->pcb6 = v12;
      if ( v12 )
      {
        tcp_bind_netif(v12, self->netif);
        tcp_arg(self->pcb6, self);
        tcp_sent(self->pcb6, sub_100010860);
        tcp_recv(self->pcb6, sub_100010874);
        tcp_err(self->pcb6, sub_1000108B8);
        tcp_poll(self->pcb6, sub_1000108C8, 1);
      }
    }
  }
  p_pcb4 = &self->pcb4;
  pcb4 = self->pcb4;
  if ( pcb4 )
  {
    if ( (config & 4) == 0 )
    {
LABEL_18:
      v16 = objc_retain(v8);
      p_pcb4 = &self->pcb6;
      v17 = v9;
      goto LABEL_20;
    }
LABEL_16:
    pcb6 = self->pcb6;
    if ( pcb4 && !pcb6 )
      goto LABEL_18;
LABEL_19:
    v16 = objc_retain(v9);
    v17 = v8;
    pcb4 = pcb6;
LABEL_20:
    v18 = *p_pcb4;
    v19 = objc_retain(v17);
    stateIndex = self->stateIndex;
    v21 = objc_retainAutoreleasedReturnValue(
            -[DLWLwipSocket connectPcb:address:stateIndex:](
              self,
              "connectPcb:address:stateIndex:",
              pcb4,
              v16,
              stateIndex));
    v22 = v21;
    if ( v19 )
      v23 = 1;
    else
      v23 = v21 == 0;
    v24 = v23;
    if ( v23 )
    {
      if ( v18 && v19 )
      {
        v31 = a5;
        v25 = dispatch_time(0, (__int64)(self->alternateAddressDelay * 1000000000.0));
        socketQueue = (NSObject *)self->socketQueue;
        block[0] = _NSConcreteStackBlock;
        block[1] = 3254779904LL;
        block[2] = sub_1000108D8;
        block[3] = &unk_100718AC0;
        v35 = stateIndex;
        block[4] = self;
        v34 = v18;
        v33 = objc_retain(v19);
        v26 = v25;
        a5 = v31;
        dispatch_after(v26, socketQueue, block);
        objc_release(v33);
      }
      if ( !a5 )
        goto LABEL_36;
      v27 = 0;
    }
    else
    {
      if ( !a5 )
      {
LABEL_36:
        objc_release(v22);
        objc_release(v19);
        objc_release(v16);
        goto LABEL_37;
      }
      v28 = objc_retainAutorelease(v21);
      v27 = v22;
    }
    *a5 = v27;
    goto LABEL_36;
  }
  pcb6 = self->pcb6;
  if ( pcb6 )
  {
    if ( (config & 4) == 0 )
      goto LABEL_19;
    goto LABEL_16;
  }
  v24 = 0;
  if ( a5 )
    *a5 = objc_autorelease(
            objc_retainAutoreleasedReturnValue(
              -[DLWLwipSocket errorWithCode:message:](
                self,
                "errorWithCode:message:",
                4,
                CFSTR("failed to create tcp pcb"))));
LABEL_37:
  objc_release(v9);
  objc_release(v8);
  return v24;
}