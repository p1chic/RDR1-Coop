// Personajes elegibles en el menu. Numeros de eActorEnum; los nombres propios salen del papel que tienen en esa lista.
#pragma once
struct Personaje {
    int modelo;
    const char* nombre;
    bool undead;  // solo existe en Undead Nightmare
};
inline constexpr int MODELO_SEGURO = 547;
inline constexpr int MARSTON = 0;  // el de la partida, con su ropa. El 1281 es otro John que solo trae Undead Nightmare
inline constexpr Personaje PERSONAJES[] = {
    {MARSTON, "John Marston", false},
    {547, "Marshal Johnson", false},     {551, "Bonnie MacFarlane", false},  {608, "Drew MacFarlane", false},
    {550, "Amos, el capataz", false},    {558, "Landon Ricketts", false},    {546, "Nigel West Dickens", false},
    {545, "Seth", false},                {548, "Irish", false},              {586, "Welsh", false},
    {584, "French", false},              {588, "Ayudante del marshal 1", false}, {590, "Ayudante del marshal 2", false},
    {553, "Abraham Reyes", false},       {555, "Luisa Fortuna", false},      {556, "Vincente de Santa", false},
    {580, "Agustín Allende", false},     {627, "Dutch van der Linde", false}, {582, "Bill Williamson", false},
    {626, "Javier Escuella", false},     {559, "Edgar Ross", false},         {641, "Archer Fordham", false},
    {561, "Harold MacDougal", false},    {562, "Nastas", false},             {646, "Uncle", false},
    {698, "Abigail Marston", false},     {613, "Madre superiora", false},    {356, "Viejo pistolero", false},
    {452, "Marshal de EE. UU.", false},  {375, "Soldado de EE. UU.", false}, {379, "Soldado mexicano", false},
    {1283, "Herbert Moon", true},       {1254, "Zombi", true},
    {1214, "Zombi grande", true},        {1228, "Uncle zombi", true},        {1263, "Sasquatch", true},
};
inline const char* NombrePersonaje(int m) {
    for (auto& p : PERSONAJES) if (p.modelo == m) return p.nombre;
    return "Otro";
}
inline bool SoloUndead(int m) { return m >= 1204; }
