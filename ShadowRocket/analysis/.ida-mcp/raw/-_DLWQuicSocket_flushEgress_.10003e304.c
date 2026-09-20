// -[DLWQuicSocket flushEgress] @ 0x10003e304
void __cdecl -[DLWQuicSocket flushEgress](DLWQuicSocket *self, SEL a2)
{
  DLWMkcpObfs *obfs; // x0
  __int64 v4; // x21
  __int64 v5; // x0
  __int64 v6; // x0
  NSString *v7; // x20
  id v8; // x21
  _QWORD v9[2]; // [xsp+8h] [xbp-508h] BYREF
  _BYTE v10[1213]; // [xsp+1Bh] [xbp-4F5h] BYREF

  obfs = self->obfs;
  if ( obfs )
  {
    obfs = (DLWMkcpObfs *)-[DLWMkcpObfs size](obfs, "size");
    v4 = (unsigned int)obfs;
  }
  else
  {
    v4 = 0;
  }
  if ( self->conn )
  {
    if ( self->currentWrite )
      goto LABEL_10;
    while ( 1 )
    {
      v5 = ngtcp2_system_timestamp(obfs);
      v6 = ngtcp2_conn_write_pkt_versioned(self->conn, 0, 1, 0, &v10[v4], 1213 - v4, v5);
      if ( v6 <= 0 )
        break;
      v9[0] = v10;
      v9[1] = v6 + v4;
      obfs = (DLWMkcpObfs *)-[DLWQuicSocket writeVecs:length:](self, "writeVecs:length:", v9, 1);
      if ( self->currentWrite )
        goto LABEL_10;
    }
    if ( v6 < 0 )
    {
      v7 = objc_retainAutoreleasedReturnValue(
             +[NSString stringWithFormat:](
               &OBJC_CLASS___NSString,
               "stringWithFormat:",
               CFSTR("ngtcp2_conn_writev_stream returned error: %s"),
               ngtcp2_strerror(v6)));
      v8 = objc_retainAutoreleasedReturnValue(-[DLWQuicSocket otherError:](self, "otherError:", v7));
      -[DLWQuicSocket closeWithError:](self, "closeWithError:", v8);
      objc_release(v8);
      objc_release(v7);
    }
    else
    {
LABEL_10:
      -[DLWQuicSocket updateFlushTimer](self, "updateFlushTimer");
    }
  }
}
