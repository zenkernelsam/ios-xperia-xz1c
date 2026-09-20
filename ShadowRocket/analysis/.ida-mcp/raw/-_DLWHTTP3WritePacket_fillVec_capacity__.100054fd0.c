// -[DLWHTTP3WritePacket fillVec:capacity:] @ 0x100054fd0
unsigned __int64 __cdecl -[DLWHTTP3WritePacket fillVec:capacity:](
        DLWHTTP3WritePacket *self,
        SEL a2,
        nghttp3_vec *a3,
        unsigned __int64 a4)
{
  NSArray *v6; // x20
  void *v7; // x0
  void *v8; // x22
  unsigned __int64 v9; // x21
  __int64 v10; // x24
  unsigned __int64 *p_var1; // x25
  __int64 v12; // x26
  __int64 v13; // x27
  unsigned __int64 *v14; // x28
  void *v15; // x23
  __int128 v17; // [xsp+0h] [xbp-120h] BYREF
  __int128 v18; // [xsp+10h] [xbp-110h]
  __int128 v19; // [xsp+20h] [xbp-100h]
  __int128 v20; // [xsp+30h] [xbp-F0h]
  _BYTE v21[128]; // [xsp+40h] [xbp-E0h] BYREF

  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v20 = 0u;
  v6 = objc_retain(self->buffers);
  v7 = -[NSArray countByEnumeratingWithState:objects:count:](
         v6,
         "countByEnumeratingWithState:objects:count:",
         &v17,
         v21,
         16);
  if ( v7 )
  {
    v8 = v7;
    v9 = 0;
    v10 = *(_QWORD *)v18;
    p_var1 = &a3->var1;
LABEL_3:
    v12 = 0;
    if ( a4 >= v9 )
      v13 = a4 - v9;
    else
      v13 = 0;
    v14 = &p_var1[2 * v9];
    while ( 1 )
    {
      if ( *(_QWORD *)v18 != v10 )
        objc_enumerationMutation(v6);
      if ( v13 == v12 )
        break;
      v15 = *(void **)(*((_QWORD *)&v17 + 1) + 8 * v12);
      if ( !objc_msgSend(v15, "length", (_QWORD)v17) )
        break;
      *(v14 - 1) = (unsigned __int64)objc_msgSend(objc_retainAutorelease(v15), "bytes");
      *v14 = (unsigned __int64)objc_msgSend(v15, "length");
      v14 += 2;
      ++v9;
      if ( v8 == (void *)++v12 )
      {
        v8 = -[NSArray countByEnumeratingWithState:objects:count:](
               v6,
               "countByEnumeratingWithState:objects:count:",
               &v17,
               v21,
               16);
        if ( v8 )
          goto LABEL_3;
        break;
      }
    }
  }
  else
  {
    v9 = 0;
  }
  objc_release(v6);
  return v9;
}
