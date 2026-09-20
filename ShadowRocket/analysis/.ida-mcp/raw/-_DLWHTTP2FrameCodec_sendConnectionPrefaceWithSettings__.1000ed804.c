// -[DLWHTTP2FrameCodec sendConnectionPrefaceWithSettings:] @ 0x1000ed804
void __cdecl -[DLWHTTP2FrameCodec sendConnectionPrefaceWithSettings:](DLWHTTP2FrameCodec *self, SEL a2, id a3)
{
  id v4; // x0
  void *v5; // x20
  id v6; // x21
  void *v7; // x0
  void *v8; // x23
  unsigned __int64 v9; // x22
  __int64 v10; // x25
  __int64 v11; // x28
  unsigned __int64 v12; // x27
  _DWORD *v13; // x26
  void *v14; // x24
  void *v15; // x24
  __int128 v16; // [xsp+10h] [xbp-1A0h] BYREF
  __int128 v17; // [xsp+20h] [xbp-190h]
  __int128 v18; // [xsp+30h] [xbp-180h]
  __int128 v19; // [xsp+40h] [xbp-170h]
  _BYTE v20[128]; // [xsp+50h] [xbp-160h] BYREF
  _OWORD v21[8]; // [xsp+D0h] [xbp-E0h] BYREF

  v4 = objc_retain(a3);
  v5 = v4;
  if ( v4 )
  {
    v18 = 0u;
    v19 = 0u;
    v16 = 0u;
    v17 = 0u;
    v6 = objc_retain(v4);
    v7 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
    if ( v7 )
    {
      v8 = v7;
      v9 = 0;
      v10 = *(_QWORD *)v17;
LABEL_4:
      v11 = 0;
      if ( v9 <= 0x10 )
        v12 = 16 - v9;
      else
        v12 = 0;
      v13 = (_DWORD *)v21 + 2 * v9 + 1;
      while ( 1 )
      {
        if ( *(_QWORD *)v17 != v10 )
          objc_enumerationMutation(v6);
        if ( v12 == v11 )
          break;
        v14 = *(void **)(*((_QWORD *)&v16 + 1) + 8 * v11);
        *(v13 - 1) = (unsigned int)objc_msgSend(v14, "unsignedIntValue");
        v15 = objc_retainAutoreleasedReturnValue(objc_msgSend(v6, "objectForKeyedSubscript:", v14));
        *v13 = (unsigned int)objc_msgSend(v15, "unsignedIntValue");
        v13 += 2;
        objc_release(v15);
        ++v9;
        if ( v8 == (void *)++v11 )
        {
          v8 = objc_msgSend(v6, "countByEnumeratingWithState:objects:count:", &v16, v20, 16);
          if ( v8 )
            goto LABEL_4;
          break;
        }
      }
    }
    else
    {
      v9 = 0;
    }
    objc_release(v6);
  }
  else
  {
    v21[0] = xmmword_10055F7D0;
    v9 = 2;
  }
  nghttp2_submit_settings(self->_session, 0, v21, v9);
  -[DLWHTTP2FrameCodec sendSession](self, "sendSession");
  objc_release(v5);
}
