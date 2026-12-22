; drawRect empieza como el real: mira su indicador de listo con cmp byte ptr [rip+x],0
EXTERN g_listo:BYTE
EXTERN RectReal:PROC
.code
RectAsm PROC
    cmp byte ptr [g_listo], 0
    jmp RectReal
RectAsm ENDP
END
