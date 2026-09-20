// -[DLWChainSocket setServer:] @ 0x100082f58 size=0x150
void __cdecl -[DLWChainSocket setServer:](DLWChainSocket *self, SEL a2, id a3)
{
  id v5; // x19
  DLWChainSocket *v6; // x0
  __int64 v7; // x2
  void *v8; // x21
  unsigned int v9; // w22
  void *v10; // x21
  unsigned __int8 v11; // w22

  v5 = objc_retain(a3);
  objc_storeStrong((id *)&self->_server, a3);
  -[DLWChainSocket setType:](self, "setType:", 0);
  if ( (unsigned int)objc_msgSend(v5, "supportsL3") )
  {
    v6 = self;
    v7 = 3;
LABEL_14:
    -[DLWChainSocket setType:](v6, "setType:", v7);
    goto LABEL_15;
  }
  if ( -[DLWChainSocket isDatagram](self, "isDatagram")
    && (v8 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "type")),
        v9 = (unsigned int)objc_msgSend(v8, "isEqualToString:", CFSTR("Sudoku")),
        objc_release(v8),
        v9) )
  {
    -[DLWChainSocket setType:](self, "setType:", 0);
  }
  else
  {
    if ( (unsigned int)objc_msgSend(v5, "isSingleQuic") )
    {
      v6 = self;
      v7 = 4;
      goto LABEL_14;
    }
    if ( (unsigned int)objc_msgSend(v5, "supportsMux") )
    {
      if ( !-[DLWChainSocket isDatagram](self, "isDatagram")
        || (v10 = objc_retainAutoreleasedReturnValue(objc_msgSend(v5, "type")),
            v11 = (unsigned __int8)objc_msgSend(v10, "isEqualToString:", CFSTR("Snell")),
            objc_release(v10),
            (v11 & 1) == 0) )
      {
        v6 = self;
        v7 = 2;
        goto LABEL_14;
      }
    }
  }
  if ( ((unsigned int)objc_msgSend(v5, "supportsPluginForward") & 1) == 0 )
    -[DLWChainSocket setFastOpenEnabled:](self, "setFastOpenEnabled:", (unsigned int)objc_msgSend(v5, "tfo") != 0);
LABEL_15:
  objc_release(v5);
}