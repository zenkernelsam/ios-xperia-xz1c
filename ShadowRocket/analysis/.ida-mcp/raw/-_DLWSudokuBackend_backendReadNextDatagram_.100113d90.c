// -[DLWSudokuBackend backendReadNextDatagram] @ 0x100113d90 size=0x164
id __cdecl -[DLWSudokuBackend backendReadNextDatagram](DLWSudokuBackend *self, SEL a2)
{
  unsigned __int64 v3; // x20
  NSMutableArray *v4; // x21
  void *v5; // x22
  NSMutableArray *v6; // x0
  NSMutableArray *v7; // x21
  unsigned __int64 v8; // x20
  void *v9; // x20
  unsigned __int64 v10; // x21
  NSMutableArray *v11; // x22
  void *v12; // x23
  NSMutableArray *v13; // x21
  void *v14; // x22
  NSMutableArray *v16; // x21

  v3 = -[DLWSudokuBackend uotPacketIndex](self, "uotPacketIndex");
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
  v5 = -[NSMutableArray count](v4, "count");
  objc_release(v4);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
  v7 = v6;
  if ( v3 >= (unsigned __int64)v5 )
  {
    -[NSMutableArray removeAllObjects](v6, "removeAllObjects");
    objc_release(v7);
    v9 = 0;
LABEL_6:
    -[DLWSudokuBackend setUotPacketIndex:](self, "setUotPacketIndex:", 0);
    return objc_autoreleaseReturnValue(v9);
  }
  v8 = -[DLWSudokuBackend uotPacketIndex](self, "uotPacketIndex");
  -[DLWSudokuBackend setUotPacketIndex:](self, "setUotPacketIndex:", v8 + 1);
  v9 = objc_retainAutoreleasedReturnValue(-[NSMutableArray objectAtIndexedSubscript:](v7, "objectAtIndexedSubscript:", v8));
  objc_release(v7);
  v10 = -[DLWSudokuBackend uotPacketIndex](self, "uotPacketIndex");
  v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
  v12 = -[NSMutableArray count](v11, "count");
  objc_release(v11);
  if ( (void *)v10 == v12 )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
    v14 = -[NSMutableArray count](v13, "count");
    objc_release(v13);
    if ( (unsigned __int64)v14 < 0x41 )
    {
      v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
      -[NSMutableArray removeAllObjects](v16, "removeAllObjects");
      objc_release(v16);
    }
    else
    {
      -[DLWSudokuBackend setUotPackets:](self, "setUotPackets:", 0);
    }
    goto LABEL_6;
  }
  return objc_autoreleaseReturnValue(v9);
}