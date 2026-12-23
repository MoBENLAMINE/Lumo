package io.github.mobenlamine.lumo.companion

/**
 * The computer's themes, as qml/Themes.js resolves them for dark and for light.
 * Generated from it, not typed: when a preset changes there, generate it again.
 */
object Looks {
    val classic = Look(
        "classic",
        LookSide(
            bg = 0xFF09090D, bg2 = 0xFF111118, card = 0xFF15151C, control = 0xFF1F1F28, line = 0xFF262630,
            text = 0xFFF3F3F7, dim = 0xFF9C9CAA, faint = 0xFF70707B, accent = 0xFFD97757,
            good = 0xFF3DD68C, warn = 0xFFF5C451, bad = 0xFFFF6B6B, info = 0xFF7DD3FC, shell = 0xFF2C3541,
            tones = listOf(0xFF1C2B3A, 0xFF17301F, 0xFF3A2E12, 0xFF3A1E16, 0xFF15151C),
            radius = 14, buttons = "round", outline = 0, frame = "notch", nav = "rail", toned = false,
            pattern = "none", font = "", headFont = "", mono = "",
        ),
        LookSide(
            bg = 0xFFF3F3F6, bg2 = 0xFFE9E9EF, card = 0xFFFFFFFF, control = 0xFFE9E9F0, line = 0xFFD9D9E2,
            text = 0xFF15151B, dim = 0xFF5C5C6A, faint = 0xFF898994, accent = 0xFFC05A38,
            good = 0xFF14804F, warn = 0xFF8F5F00, bad = 0xFFC43333, info = 0xFF0B69A3, shell = 0xFFC9CDD6,
            tones = listOf(0xFFE1F0FB, 0xFFDFF5E9, 0xFFFDF0CF, 0xFFFBDFDC, 0xFFFFFFFF),
            radius = 14, buttons = "round", outline = 0, frame = "notch", nav = "rail", toned = false,
            pattern = "none", font = "", headFont = "", mono = "",
        ),
    )

    private val veilleuse = Look(
        "veilleuse",
        LookSide(
            bg = 0xFF000000, bg2 = 0xFF000000, card = 0xFF0E0E11, control = 0xFF1D1D22, line = 0xFF26262D,
            text = 0xFFFFFFFF, dim = 0xFFA3A3AE, faint = 0xFF72727A, accent = 0xFFF0A07E,
            good = 0xFF6FE3A5, warn = 0xFFFFC85C, bad = 0xFFFF7A6B, info = 0xFF8FE3FF, shell = 0xFF2C3541,
            tones = listOf(0xFF0C1B22, 0xFF0E2018, 0xFF241B0A, 0xFF26110D, 0xFF0E0E11),
            radius = 18, buttons = "round", outline = 0, frame = "notch", nav = "words", toned = false,
            pattern = "light", font = "Bricolage Grotesque", headFont = "Bricolage Grotesque", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFFFFCF7, bg2 = 0xFFFFFCF7, card = 0xFFFBF4EB, control = 0xFFF3E8DD, line = 0xFFEBDDD0,
            text = 0xFF1D1512, dim = 0xFF6B5E56, faint = 0xFF978D86, accent = 0xFFB24D28,
            good = 0xFF11754A, warn = 0xFF995000, bad = 0xFFB3352A, info = 0xFF0B6C9C, shell = 0xFFE4D3C4,
            tones = listOf(0xFFE3F0F6, 0xFFE0F1E7, 0xFFFBEBCF, 0xFFFADFD8, 0xFFFBF4EB),
            radius = 18, buttons = "round", outline = 0, frame = "notch", nav = "words", toned = false,
            pattern = "light", font = "Bricolage Grotesque", headFont = "Bricolage Grotesque", mono = "JetBrains Mono",
        ),
    )

    private val zellige = Look(
        "zellige",
        LookSide(
            bg = 0xFF0B1222, bg2 = 0xFF0B1222, card = 0xFF1C294B, control = 0xFF2C3B69, line = 0xFF3A4C7D,
            text = 0xFFF2F5FF, dim = 0xFFA9B5D6, faint = 0xFF7A84A0, accent = 0xFFF4B63A,
            good = 0xFF59D3A8, warn = 0xFFF4B63A, bad = 0xFFFF9372, info = 0xFF8FA1FF, shell = 0xFF3D53E2,
            tones = listOf(0xFF26397E, 0xFF12392F, 0xFF5A4208, 0xFF6B2C1C, 0xFF1C294B),
            radius = 2, buttons = "square", outline = 0, frame = "mosaic", nav = "stars", toned = true,
            pattern = "zellige", font = "Readex Pro", headFont = "Reem Kufi", mono = "Sometype Mono",
        ),
        LookSide(
            bg = 0xFFFBFCFA, bg2 = 0xFFFBFCFA, card = 0xFFE4EAF8, control = 0xFFFFFFFF, line = 0xFFB9C6E8,
            text = 0xFF14203A, dim = 0xFF4C5670, faint = 0xFF818899, accent = 0xFF2F45D0,
            good = 0xFF0B7A5E, warn = 0xFF805300, bad = 0xFFA93616, info = 0xFF2F45D0, shell = 0xFF2F45D0,
            tones = listOf(0xFFCBD6FA, 0xFFCDE9DD, 0xFFFBD581, 0xFFF3C4B2, 0xFFE4EAF8),
            radius = 2, buttons = "square", outline = 0, frame = "mosaic", nav = "stars", toned = true,
            pattern = "zellige", font = "Readex Pro", headFont = "Reem Kufi", mono = "Sometype Mono",
        ),
    )

    private val cartouche = Look(
        "cartouche",
        LookSide(
            bg = 0xFF260E10, bg2 = 0xFF260E10, card = 0xFF3A1615, control = 0xFF5A241A, line = 0xFF8F4A33,
            text = 0xFFFFE6D2, dim = 0xFFF29A72, faint = 0xFFB57055, accent = 0xFFF29A72,
            good = 0xFFFFE6D2, warn = 0xFFF29A72, bad = 0xFFFF8E70, info = 0xFFFFE6D2, shell = 0xFF2C3541,
            tones = listOf(0xFF3A1615, 0xFF3A1615, 0xFF6A2A1C, 0xFF6A2A1C, 0xFF260E10),
            radius = 5, buttons = "square", outline = 2, frame = "console", nav = "tabs", toned = true,
            pattern = "screen", font = "Sometype Mono", headFont = "Jersey 15", mono = "Sometype Mono",
        ),
        LookSide(
            bg = 0xFFFCE3CC, bg2 = 0xFFFCE3CC, card = 0xFFFCE3CC, control = 0xFFF6C5A3, line = 0xFFD98B63,
            text = 0xFF2B0F12, dim = 0xFF84351F, faint = 0xFFA86953, accent = 0xFFA8472C,
            good = 0xFF2B0F12, warn = 0xFF84351F, bad = 0xFF9A2D18, info = 0xFF2B0F12, shell = 0xFFD9DCE2,
            tones = listOf(0xFFFCE3CC, 0xFFFCE3CC, 0xFFF6C09B, 0xFFF2AE8A, 0xFFFCE3CC),
            radius = 5, buttons = "square", outline = 2, frame = "console", nav = "tabs", toned = true,
            pattern = "screen", font = "Sometype Mono", headFont = "Jersey 15", mono = "Sometype Mono",
        ),
    )

    private val windows = Look(
        "windows",
        LookSide(
            bg = 0xFF202228, bg2 = 0xFF1C1E23, card = 0xFF2B2E35, control = 0xFF383C44, line = 0xFF3F434C,
            text = 0xFFFFFFFF, dim = 0xFFC2C5CB, faint = 0xFF91949A, accent = 0xFF60CDFF,
            good = 0xFF6CCB5F, warn = 0xFFFCE100, bad = 0xFFFF99A4, info = 0xFF60CDFF, shell = 0xFF2C3541,
            tones = listOf(0xFF1E3340, 0xFF23361F, 0xFF3B3712, 0xFF442A2D, 0xFF2B2E35),
            radius = 6, buttons = "soft", outline = 1, frame = "panel", nav = "side", toned = false,
            pattern = "none", font = "", headFont = "", mono = "",
        ),
        LookSide(
            bg = 0xFFF3F3F3, bg2 = 0xFFEBEEF3, card = 0xFFFFFFFF, control = 0xFFF4F5F7, line = 0xFFDEE0E4,
            text = 0xFF1A1A1C, dim = 0xFF5C5F66, faint = 0xFF898B90, accent = 0xFF005FB8,
            good = 0xFF0F7B0F, warn = 0xFF8F5500, bad = 0xFFC42B1C, info = 0xFF005FB8, shell = 0xFFD5D8DE,
            tones = listOf(0xFFDDEBF7, 0xFFDFF6DD, 0xFFFFF4CE, 0xFFFDE7E9, 0xFFFFFFFF),
            radius = 6, buttons = "soft", outline = 1, frame = "panel", nav = "side", toned = false,
            pattern = "none", font = "", headFont = "", mono = "",
        ),
    )

    private val tahoe = Look(
        "tahoe",
        LookSide(
            bg = 0xFF123B7E, bg2 = 0xFF0A2352, card = 0x1DFFFFFF, control = 0x2BFFFFFF, line = 0x29FFFFFF,
            text = 0xFFFFFFFF, dim = 0xFFD3E1F5, faint = 0xFF99AFD1, accent = 0xFF5CB0FF,
            good = 0xFF7CF0A2, warn = 0xFFFFD479, bad = 0xFFFFABA4, info = 0xFFA5DBFF, shell = 0xFF2C3541,
            tones = listOf(0x335AB5FF, 0x2E5AF096, 0x33FFC850, 0x33FF6E64, 0x1DFFFFFF),
            radius = 20, buttons = "round", outline = 1, frame = "panel", nav = "rail", toned = false,
            pattern = "none", font = "Inter", headFont = "Inter", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFD6E9FB, bg2 = 0xFFCFE4F9, card = 0xA6FFFFFF, control = 0xD9FFFFFF, line = 0x1F0E2850,
            text = 0xFF0E1B2E, dim = 0xFF40526A, faint = 0xFF6D7F96, accent = 0xFF0068D6,
            good = 0xFF0A6B2D, warn = 0xFF824800, bad = 0xFFB51F16, info = 0xFF0059B8, shell = 0xFFB9D4EE,
            tones = listOf(0xB3CDE6FF, 0xB3CFF2DB, 0xB3FCEBC2, 0xB3FBD9D5, 0xA6FFFFFF),
            radius = 20, buttons = "round", outline = 1, frame = "panel", nav = "rail", toned = false,
            pattern = "none", font = "Inter", headFont = "Inter", mono = "JetBrains Mono",
        ),
    )

    private val depenses = Look(
        "depenses",
        LookSide(
            bg = 0xFF101614, bg2 = 0xFF101614, card = 0xFF18201D, control = 0xFF222B28, line = 0xFF2C3632,
            text = 0xFFECEFEC, dim = 0xFFA9B3AE, faint = 0xFF7B8480, accent = 0xFFAAC5C0,
            good = 0xFF54D6A8, warn = 0xFFFFC97A, bad = 0xFFFFB4AB, info = 0xFF8FB3E8, shell = 0xFF2C3541,
            tones = listOf(0xFF1A2838, 0xFF143028, 0xFF352A14, 0xFF3A1F1C, 0xFF18201D),
            radius = 16, buttons = "soft", outline = 1, frame = "panel", nav = "dock", toned = false,
            pattern = "none", font = "Figtree", headFont = "Bricolage Grotesque", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFF5F3EE, bg2 = 0xFFF5F3EE, card = 0xFFFFFFFF, control = 0xFFEFECE4, line = 0xFFE2DED4,
            text = 0xFF16201D, dim = 0xFF4F5A55, faint = 0xFF818883, accent = 0xFF0E5A4C,
            good = 0xFF0E5A4C, warn = 0xFF7A4A12, bad = 0xFFBA1A1A, info = 0xFF1E4E9B, shell = 0xFFE2DED4,
            tones = listOf(0xFFE3EBF7, 0xFFDCEBE6, 0xFFFBEBD3, 0xFFFBE3E0, 0xFFFFFFFF),
            radius = 16, buttons = "soft", outline = 1, frame = "panel", nav = "dock", toned = false,
            pattern = "none", font = "Figtree", headFont = "Bricolage Grotesque", mono = "JetBrains Mono",
        ),
    )

    private val ligne = Look(
        "ligne",
        LookSide(
            bg = 0xFF0F1624, bg2 = 0xFF0F1624, card = 0xFF182236, control = 0xFF2A3957, line = 0xFF2D3A55,
            text = 0xFFF4F7FC, dim = 0xFFA6B3CB, faint = 0xFF798499, accent = 0xFF5AA2FF,
            good = 0xFF3DD18C, warn = 0xFFFFD04A, bad = 0xFFFF7A6E, info = 0xFF5AA2FF, shell = 0xFF0A0F1A,
            tones = listOf(0xFF16305A, 0xFF123A2C, 0xFF443708, 0xFF4A2020, 0xFF182236),
            radius = 5, buttons = "square", outline = 1, frame = "panel", nav = "line", toned = false,
            pattern = "none", font = "Overpass", headFont = "Overpass", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFF4F6FA, bg2 = 0xFFF4F6FA, card = 0xFFFFFFFF, control = 0xFFE7ECF4, line = 0xFFD5DCE8,
            text = 0xFF10192B, dim = 0xFF54617A, faint = 0xFF848EA0, accent = 0xFF0B5FD0,
            good = 0xFF007A4B, warn = 0xFF805600, bad = 0xFFC22B28, info = 0xFF0B5FD0, shell = 0xFF10192B,
            tones = listOf(0xFFDCE9FB, 0xFFD8F0E5, 0xFFFFEDB0, 0xFFFADAD8, 0xFFFFFFFF),
            radius = 5, buttons = "square", outline = 1, frame = "panel", nav = "line", toned = false,
            pattern = "none", font = "Overpass", headFont = "Overpass", mono = "JetBrains Mono",
        ),
    )

    private val synthe = Look(
        "synthe",
        LookSide(
            bg = 0xFF24272B, bg2 = 0xFF1B1D21, card = 0xFF2C3035, control = 0xFF3B4047, line = 0xFF3E444B,
            text = 0xFFF1F3F5, dim = 0xFFA9B0B8, faint = 0xFF81878E, accent = 0xFFFF6A2B,
            good = 0xFF55DB94, warn = 0xFFFFD15C, bad = 0xFFFF8A80, info = 0xFF7CBBFF, shell = 0xFF0C0D0F,
            tones = listOf(0xFF24384F, 0xFF1F4231, 0xFF4B3E17, 0xFF4E2826, 0xFF2C3035),
            radius = 8, buttons = "soft", outline = 0, frame = "panel", nav = "keys", toned = false,
            pattern = "grid", font = "Archivo", headFont = "Archivo", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFDDE1E5, bg2 = 0xFFCBD0D6, card = 0xFFECEFF2, control = 0xFFFAFBFC, line = 0xFFC6CCD3,
            text = 0xFF1C2025, dim = 0xFF4F5760, faint = 0xFF7A8088, accent = 0xFFD4430A,
            good = 0xFF0B6A40, warn = 0xFF775000, bad = 0xFFB0241B, info = 0xFF1656B4, shell = 0xFF15181B,
            tones = listOf(0xFFD5E3F6, 0xFFD2EBDE, 0xFFFAE7B0, 0xFFF6D2CE, 0xFFECEFF2),
            radius = 8, buttons = "soft", outline = 0, frame = "panel", nav = "keys", toned = false,
            pattern = "grid", font = "Archivo", headFont = "Archivo", mono = "JetBrains Mono",
        ),
    )

    private val orbite = Look(
        "orbite",
        LookSide(
            bg = 0xFF171334, bg2 = 0xFF0F0C26, card = 0xFF231D4B, control = 0xFF362E70, line = 0xFF3A3270,
            text = 0xFFF5F1FF, dim = 0xFFB6ADD9, faint = 0xFF867FA8, accent = 0xFFFFC46B,
            good = 0xFF7BE0B0, warn = 0xFFFFCB7A, bad = 0xFFFFA19B, info = 0xFF93CEFF, shell = 0xFF463D84,
            tones = listOf(0xFF213B63, 0xFF1C4541, 0xFF4B3543, 0xFF51264A, 0xFF231D4B),
            radius = 22, buttons = "round", outline = 0, frame = "panel", nav = "orbit", toned = false,
            pattern = "orbits", font = "Instrument Sans", headFont = "Instrument Sans", mono = "JetBrains Mono",
        ),
        LookSide(
            bg = 0xFFF4F8FC, bg2 = 0xFFE3EDF7, card = 0xFFFFFFFF, control = 0xFFDFE9F5, line = 0xFFD3DEEC,
            text = 0xFF1B2450, dim = 0xFF5A648C, faint = 0xFF8890AE, accent = 0xFF2F3F9E,
            good = 0xFF0E7350, warn = 0xFF8F4C00, bad = 0xFFBB2F26, info = 0xFF1D66AB, shell = 0xFFC5D3E6,
            tones = listOf(0xFFDCECFA, 0xFFDBF2E8, 0xFFFDEBD3, 0xFFFBE0DD, 0xFFFFFFFF),
            radius = 22, buttons = "round", outline = 0, frame = "panel", nav = "orbit", toned = false,
            pattern = "orbits", font = "Instrument Sans", headFont = "Instrument Sans", mono = "JetBrains Mono",
        ),
    )

    val all = listOf(classic, veilleuse, zellige, cartouche, windows, tahoe, depenses, ligne, synthe, orbite)

    /** The preset of that name, Classic for a name nobody knows. */
    fun preset(id: String?): Look = all.firstOrNull { it.id == id } ?: classic
}
