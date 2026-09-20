// -[DLWLwipSocket tryGracefulClose] @ 0x1000116b0
void __cdecl -[DLWLwipSocket tryGracefulClose](DLWLwipSocket *self, SEL a2)
{
  OpenSSLContext *opensslContext; // x8
  __int64 v5; // x0
  unsigned int v6; // w20
  id v7; // x23
  unsigned int v8; // w22
  id v9; // x21
  id v10; // x20
  id v11; // [xsp+0h] [xbp-40h] BYREF
  id v12; // [xsp+8h] [xbp-38h] BYREF

  if ( (self->flags & 0x400) == 0 )
    return;
  opensslContext = self->opensslContext;
  if ( (self->flags & 0x900) != 0x100 || opensslContext == 0 )
    goto LABEL_8;
  v5 = sub_10035C924(opensslContext->var0);
  if ( (v5 & 0x80000000) == 0 )
  {
    self->flags |= 0x800u;
LABEL_8:
    v12 = 0;
    v6 = -[DLWLwipSocket closePcbGracefully:error:](self, "closePcbGracefully:error:", &self->pcb4, &v12);
    v7 = objc_retain(v12);
    v11 = v7;
    v8 = -[DLWLwipSocket closePcbGracefully:error:](self, "closePcbGracefully:error:", &self->pcb6, &v11);
    v9 = objc_retain(v11);
    objc_release(v7);
    if ( v9 )
    {
      -[DLWLwipSocket closeWithError:abort:](self, "closeWithError:abort:", v9, 1);
    }
    else if ( (v8 & v6) == 1 )
    {
      -[DLWLwipSocket completeCloseWithError:](self, "completeCloseWithError:", self->pendingCloseError);
    }
    objc_release(v9);
    return;
  }
  if ( (sub_10035CD3C(self->opensslContext->var0, v5) & 0xFFFFFFFE) != 2 )
  {
    v10 = objc_retainAutoreleasedReturnValue(-[DLWLwipSocket tlsErrorWithStatus:](self, "tlsErrorWithStatus:", 4294957490LL));
    -[DLWLwipSocket closeWithError:abort:](self, "closeWithError:abort:", v10, 1);
    objc_release(v10);
  }
}
