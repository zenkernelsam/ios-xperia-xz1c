// -[DLWLwipSocket hasPendingPreTLSRequests] @ 0x100013124
bool __cdecl -[DLWLwipSocket hasPendingPreTLSRequests](DLWLwipSocket *self, SEL a2)
{
  NSMutableArray *v3; // x19
  void *v4; // x0
  void *v5; // x21
  __int64 v6; // x22
  __int64 v7; // x23
  void *v8; // x20
  __int64 v9; // x21
  __int64 v10; // x22
  __int128 v12; // [xsp+0h] [xbp-1C0h] BYREF
  __int128 v13; // [xsp+10h] [xbp-1B0h]
  __int128 v14; // [xsp+20h] [xbp-1A0h]
  __int128 v15; // [xsp+30h] [xbp-190h]
  __int128 v16; // [xsp+40h] [xbp-180h] BYREF
  __int128 v17; // [xsp+50h] [xbp-170h]
  __int128 v18; // [xsp+60h] [xbp-160h]
  __int128 v19; // [xsp+70h] [xbp-150h]
  _BYTE v20[128]; // [xsp+88h] [xbp-138h] BYREF
  _BYTE v21[128]; // [xsp+108h] [xbp-B8h] BYREF

  v16 = 0u;
  v17 = 0u;
  v18 = 0u;
  v19 = 0u;
  v3 = objc_retain(self->readQueue);
  v4 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v16,
         v21,
         16);
  if ( v4 )
  {
    v5 = v4;
    v6 = *(_QWORD *)v17;
LABEL_3:
    v7 = 0;
    while ( 1 )
    {
      if ( *(_QWORD *)v17 != v6 )
        objc_enumerationMutation(v3);
      if ( !(unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v16 + 1) + 8 * v7), "requiresTLS") )
        goto LABEL_18;
      if ( v5 == (void *)++v7 )
      {
        v5 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v3,
               "countByEnumeratingWithState:objects:count:",
               &v16,
               v21,
               16);
        if ( v5 )
          goto LABEL_3;
        break;
      }
    }
  }
  objc_release(v3);
  v14 = 0u;
  v15 = 0u;
  v12 = 0u;
  v13 = 0u;
  v3 = objc_retain(self->writeQueue);
  v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
         v3,
         "countByEnumeratingWithState:objects:count:",
         &v12,
         v20,
         16);
  if ( v8 )
  {
    v9 = *(_QWORD *)v13;
LABEL_11:
    v10 = 0;
    while ( 1 )
    {
      if ( *(_QWORD *)v13 != v9 )
        objc_enumerationMutation(v3);
      if ( !(unsigned int)objc_msgSend(*(id *)(*((_QWORD *)&v12 + 1) + 8 * v10), "requiresTLS", (_QWORD)v12) )
        break;
      if ( v8 == (void *)++v10 )
      {
        v8 = -[NSMutableArray countByEnumeratingWithState:objects:count:](
               v3,
               "countByEnumeratingWithState:objects:count:",
               &v12,
               v20,
               16);
        if ( v8 )
          goto LABEL_11;
        goto LABEL_19;
      }
    }
LABEL_18:
    LOBYTE(v8) = 1;
  }
LABEL_19:
  objc_release(v3);
  return (char)v8;
}
