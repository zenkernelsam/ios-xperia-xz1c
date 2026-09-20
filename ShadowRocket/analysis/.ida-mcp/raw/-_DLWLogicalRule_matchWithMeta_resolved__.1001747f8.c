// -[DLWLogicalRule matchWithMeta:resolved:] @ 0x1001747f8
bool __cdecl -[DLWLogicalRule matchWithMeta:resolved:](DLWLogicalRule *self, SEL a2, id a3, bool *a4)
{
  id v6; // x19
  NSArray *v7; // x20
  void *v8; // x0
  void *v9; // x23
  __int64 v10; // x25
  __int64 v11; // x26
  void *v12; // x24
  int v13; // w0
  unsigned int v14; // w0
  char v15; // w21
  NSString *v16; // x0
  NSString *v17; // x23
  NSString *v18; // x3
  __int128 v20; // [xsp+0h] [xbp-120h] BYREF
  __int128 v21; // [xsp+10h] [xbp-110h]
  __int128 v22; // [xsp+20h] [xbp-100h]
  __int128 v23; // [xsp+30h] [xbp-F0h]
  _BYTE v24[128]; // [xsp+48h] [xbp-D8h] BYREF

  v6 = objc_retain(a3);
  v20 = 0u;
  v21 = 0u;
  v22 = 0u;
  v23 = 0u;
  v7 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule arguments](self, "arguments", 0));
  v8 = -[NSArray countByEnumeratingWithState:objects:count:](
         v7,
         "countByEnumeratingWithState:objects:count:",
         &v20,
         v24,
         16);
  if ( v8 )
  {
    v9 = v8;
    v10 = *(_QWORD *)v21;
LABEL_3:
    v11 = 0;
    while ( 1 )
    {
      if ( *(_QWORD *)v21 != v10 )
        objc_enumerationMutation(v7);
      v12 = *(void **)(*((_QWORD *)&v20 + 1) + 8 * v11);
      v13 = -[DLWLogicalRule operator](self, "operator");
      if ( v13 > 22 )
      {
        if ( (unsigned int)(v13 - 23) >= 2 )
          goto LABEL_22;
      }
      else
      {
        if ( v13 == 20 )
        {
          if ( ((unsigned int)objc_msgSend(v12, "matchWithMeta:resolved:", v6, a4) & 1) == 0 )
            goto LABEL_28;
          goto LABEL_14;
        }
        if ( v13 != 21 )
        {
          if ( v13 == 22 )
          {
            if ( ((unsigned int)objc_msgSend(v12, "matchWithMeta:resolved:", v6, a4) & 1) == 0 )
            {
              v15 = !*a4;
              goto LABEL_31;
            }
          }
          else
          {
LABEL_22:
            if ( -[DLWLogicalRule isFinal](self, "isFinal") )
            {
              v16 = objc_retainAutoreleasedReturnValue(-[DLWLogicalRule argument](self, "argument"));
              v17 = v16;
              if ( v16 )
                v18 = v16;
              else
                v18 = (NSString *)v12;
              if ( -[DLWLogicalRule matchMeta:argument:resolved:](self, "matchMeta:argument:resolved:", v6, v18, a4) )
                v15 = !*a4;
              else
                v15 = 0;
              objc_release(v17);
              goto LABEL_31;
            }
          }
LABEL_28:
          v15 = 0;
          goto LABEL_31;
        }
      }
      if ( ((unsigned int)objc_msgSend(v12, "matchWithMeta:resolved:", v6, a4) & 1) != 0 )
      {
        v15 = 1;
LABEL_31:
        objc_release(v7);
        goto LABEL_32;
      }
LABEL_14:
      if ( v9 == (void *)++v11 )
      {
        v9 = -[NSArray countByEnumeratingWithState:objects:count:](
               v7,
               "countByEnumeratingWithState:objects:count:",
               &v20,
               v24,
               16);
        if ( v9 )
          goto LABEL_3;
        break;
      }
    }
  }
  objc_release(v7);
  v14 = -[DLWLogicalRule operator](self, "operator");
  if ( v14 <= 0x18 )
    v15 = 0x5FFFFFu >> v14;
  else
    v15 = 1;
LABEL_32:
  objc_release(v6);
  return v15 & 1;
}
