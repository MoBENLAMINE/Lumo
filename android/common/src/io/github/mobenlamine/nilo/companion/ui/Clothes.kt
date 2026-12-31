package io.github.mobenlamine.nilo.companion.ui

// Made by android/tools/clothes.mjs from the computer's qml/Clothes.js: change it there.

private val made = HashMap<String, Piece?>()

/** What Nilo wears on his head, by the computer's name for it; null for nothing, or for what this app doesn't know yet. */
internal fun headPiece(id: String): Piece? = made.getOrPut("head $id") {
    when (id) {
        "ninja" -> headNinja()
        "pirate" -> headPirate()
        "duelist" -> headDuelist()
        "samurai" -> headSamurai()
        "boxer" -> headBoxer()
        "jellaba" -> headJellaba()
        "crown" -> headCrown()
        "tarbouche" -> headTarbouche()
        "lion" -> headLion()
        "student" -> headStudent()
        "engineer" -> headEngineer()
        "military" -> headMilitary()
        "headphones" -> headHeadphones()
        "sunglasses" -> headSunglasses()
        "wizard" -> headWizard()
        "astronaut" -> headAstronaut()
        else -> null
    }
}

/** What he wears on his body. */
internal fun outfitPiece(id: String): Piece? = made.getOrPut("outfit $id") {
    when (id) {
        "ninja" -> outfitNinja()
        "pirate" -> outfitPirate()
        "duelist" -> outfitDuelist()
        "samurai" -> outfitSamurai()
        "boxer" -> outfitBoxer()
        "jellaba" -> outfitJellaba()
        "military" -> outfitMilitary()
        "medal" -> outfitMedal()
        "astronaut" -> outfitAstronaut()
        else -> null
    }
}

private fun headNinja() = Piece(
    back = listOf(
        Cloth("M92 30C106 22 114 27 127 14C126 27 118 37 98 38Z", 0xFF5FDCC0, to = 0xFF2FA88F, stroke = 0xFF1C6F60, width = 1.1f),
        Cloth("M93 33C106 36 110 45 124 45C116 54 102 52 92 40Z", 0xFF4CC9AD, to = 0xFF25917B, stroke = 0xFF1C6F60, width = 1.1f),
        Cloth("M101 32Q112 29 119 22M102 40Q109 46 116 47.5", 0, stroke = 0xFFB8F7E7, width = 1.2f, alpha = 0.7f),
    ),
    front = listOf(
        Cloth("M50 -3C80 -3 98 5 98 30V58C98 75 84 82 50 82S2 75 2 58V30C2 5 20 -3 50 -3ZM30 24A16 16 0 0 0 14 40V44Q14 57.5 28 56.5Q50 53 72 56.5Q86 57.5 86 44V40A16 16 0 0 0 70 24Z", 0xFF5A55A6, to = 0xFF363267, stroke = 0xFF8E89DC, width = 1.3f),
        Cloth("M30 24A16 16 0 0 0 14 40V44Q14 57.5 28 56.5Q50 53 72 56.5Q86 57.5 86 44V40A16 16 0 0 0 70 24Z", 0, stroke = 0xFF2A2654, width = 1.8f),
        Cloth("M10 62Q30 70 50 66M90 62Q74 73 44 74.5M16 71Q26 76 38 77.5", 0, stroke = 0xFF2A2654, width = 1.5f, alpha = 0.75f),
        Cloth("M14 14Q24 4 40 2.6M20 60.6Q34 64.4 48 61.6", 0, stroke = 0xFFA7A3EC, width = 1.5f, alpha = 0.7f),
        Cloth("M2.4 25Q50 8 97.6 25V32Q50 14.6 2.4 32Z", 0xFF5FDCC0, to = 0xFF34AF96, stroke = 0xFF1C6F60, width = 0.9f),
        Cloth("M95 24H96.5a4 4 0 0 1 4 4V32a4 4 0 0 1 -4 4H95a4 4 0 0 1 -4 -4V28a4 4 0 0 1 4 -4Z", 0xFF7CEBD2, to = 0xFF34AF96, stroke = 0xFF1C6F60, width = 1f),
        Cloth("M53.6 1.4A5.4 5.4 0 1 0 55.4 9.8A4.6 4.6 0 0 1 53.6 1.4Z", 0xFFF3EFC9),
    ),
)

private fun headPirate() = Piece(
    back = listOf(
        Cloth("M6 20C-6 22 -9 31 -19 32C-14 39 -3 37 8 28Z", 0xFFD9553F, to = 0xFFA93529, stroke = 0xFF74211A, width = 1f),
        Cloth("M6 23C-2 30 -2 40 -10 45C-1 47 7 39 10 28Z", 0xFFC8452F, to = 0xFF972C22, stroke = 0xFF74211A, width = 1f),
    ),
    front = listOf(
        Cloth("M4 27V25Q6 14 14 9H86Q94 14 96 25V27Q50 14 4 27Z", 0xFFE2614A, to = 0xFFB63E30, stroke = 0xFF74211A, width = 0.9f),
        Cloth("M12.3 18.6a1.7 1.7 0 1 0 3.4 0a1.7 1.7 0 1 0 -3.4 0Z", 0xFFFBEBD0),
        Cloth("M25.3 15.2a1.7 1.7 0 1 0 3.4 0a1.7 1.7 0 1 0 -3.4 0Z", 0xFFFBEBD0),
        Cloth("M71.3 15.2a1.7 1.7 0 1 0 3.4 0a1.7 1.7 0 1 0 -3.4 0Z", 0xFFFBEBD0),
        Cloth("M84.3 18.6a1.7 1.7 0 1 0 3.4 0a1.7 1.7 0 1 0 -3.4 0Z", 0xFFFBEBD0),
        Cloth("M-17 11C-4 6 6 -8 16 -21C27 -37 73 -37 84 -21C94 -8 104 6 117 11C104 19 82 16.5 50 16.5S-4 19 -17 11Z", 0xFF46506E, to = 0xFF232A40, stroke = 0xFFE4B54A, width = 2.6f),
        Cloth("M-3 10.4C10 4 18 -8 26 -17M103 10.4C90 4 82 -8 74 -17", 0, stroke = 0xFF6D79A0, width = 1.5f, alpha = 0.75f),
        Cloth("M36 -14L64 3M64 -14L36 3", 0, stroke = 0xFFF6F0DF, width = 3.4f),
        Cloth("M33.3 -15.6a2.1 2.1 0 1 0 4.2 0a2.1 2.1 0 1 0 -4.2 0Z", 0xFFF6F0DF),
        Cloth("M62.49999999999999 -15.6a2.1 2.1 0 1 0 4.2 0a2.1 2.1 0 1 0 -4.2 0Z", 0xFFF6F0DF),
        Cloth("M33.3 4.6a2.1 2.1 0 1 0 4.2 0a2.1 2.1 0 1 0 -4.2 0Z", 0xFFF6F0DF),
        Cloth("M62.49999999999999 4.6a2.1 2.1 0 1 0 4.2 0a2.1 2.1 0 1 0 -4.2 0Z", 0xFFF6F0DF),
        Cloth("M50 -19.5C58 -19.5 61.4 -14 60.4 -8.4Q60 -5 56 -4V-0.6Q50 2 44 -0.6V-4Q40 -5 39.6 -8.4C38.6 -14 42 -19.5 50 -19.5Z", 0xFFFFFAEC, to = 0xFFE2D8BF, stroke = 0xFF232A40, width = 1.3f),
        Cloth("M43.7 -9.6a2.3 2.3 0 1 0 4.6 0a2.3 2.3 0 1 0 -4.6 0Z", 0xFF232A40),
        Cloth("M51.7 -9.6a2.3 2.3 0 1 0 4.6 0a2.3 2.3 0 1 0 -4.6 0Z", 0xFF232A40),
        Cloth("M48 -3V-0.6M52 -3V-0.6", 0, stroke = 0xFF232A40, width = 1f),
    ),
)

private fun headDuelist() = Piece(
    back = listOf(
        Cloth("M70 -10C82 -36 108 -44 124 -28C134 -16 128 -2 116 4C119 -6 114 -12 106 -11C96 -10 88 -2 78 4Z", 0xFFFFFFFF, to = 0xFFD9DEEA, stroke = 0xFF9BA4B8, width = 1.2f),
        Cloth("M78 -3C88 -20 104 -29 120 -20M92 -17L90 -26M102 -22L103 -31M112 -22.6L117 -29M117 -18L125 -17", 0, stroke = 0xFFA9B2C6, width = 1.2f),
    ),
    front = listOf(
        Cloth("M20 4C18 -20 28 -27 41 -24Q50 -19.5 59 -24C72 -27 82 -20 80 4Z", 0xFFA23A5E, to = 0xFF762543, stroke = 0xFF4C1429, width = 1.3f),
        Cloth("M41 -20Q45 -12 44 -4M31 -18Q28 -11 28 -5", 0, stroke = 0xFFD26C8E, width = 1.5f, alpha = 0.65f),
        Cloth("M19.6 -3Q50 6 80.4 -3V6H19.6Z", 0xFFF1E4C6, to = 0xFFCDB98C, stroke = 0xFF4C1429, width = 0.8f),
        Cloth("M-20 4C-8 8 4 1 20 1.5Q50 6 80 1.5C96 1 108 6 120 -4C116 14 92 19 50 19S-14 18 -20 4Z", 0xFFB4446B, to = 0xFF7F2A4A, stroke = 0xFF4C1429, width = 1.3f),
        Cloth("M-13 8.6C8 15 28 15.6 50 15.6S96 15 113 4", 0, stroke = 0xFFDD7C9C, width = 1.3f, alpha = 0.7f),
        Cloth("M68 -4.4H74a2 2 0 0 1 2 2V2.5999999999999996a2 2 0 0 1 -2 2H68a2 2 0 0 1 -2 -2V-2.4000000000000004a2 2 0 0 1 2 -2Z", 0, stroke = 0xFFE8BC52, width = 2.2f),
    ),
)

private fun headSamurai() = Piece(
    back = listOf(
        Cloth("M10 6C-4 14 -12 26 -17 42Q-6 47 8 46V20ZM90 6C104 14 112 26 117 42Q106 47 92 46V20Z", 0xFFB53343, to = 0xFF7C1D2B, stroke = 0xFF470D17, width = 1.3f),
        Cloth("M-6 24.6Q2 27.6 8 27.4M-12 33.6Q-1 37.4 8 37M106 24.6Q98 27.6 92 27.4M112 33.6Q101 37.4 92 37", 0, stroke = 0xFFF0C05A, width = 1.5f),
    ),
    front = listOf(
        Cloth("M5 20C5 -12 24 -25 50 -25S95 -12 95 20Q50 7 5 20Z", 0xFF3A4058, to = 0xFF1E2233, stroke = 0xFF10131F, width = 1.3f),
        Cloth("M50 -24V8M33 -21.6Q26 -8 26 10M67 -21.6Q74 -8 74 10M18 -12Q12 0 13 14M82 -12Q88 0 87 14", 0, stroke = 0xFF636B8C, width = 1.4f, alpha = 0.8f),
        Cloth("M-3 27Q0 15 12 11Q50 -1 88 11Q100 15 103 27Q50 7 -3 27Z", 0xFFC63C4D, to = 0xFF8A2231, stroke = 0xFF470D17, width = 1.2f),
        Cloth("M3 21.6Q50 4.6 97 21.6", 0, stroke = 0xFFF0C05A, width = 1.4f),
        Cloth("M46 2C30 -4 20 -20 24 -45C29 -27 38 -16 50 -13C62 -16 71 -27 76 -45C80 -20 70 -4 54 2Z", 0xFFFFDC7A, to = 0xFFD79A2B, stroke = 0xFF80560F, width = 1.2f),
        Cloth("M44.4 -3.4a5.6 5.6 0 1 0 11.2 0a5.6 5.6 0 1 0 -11.2 0Z", 0xFFC63C4D, to = 0xFF8A2231, stroke = 0xFF80560F, width = 1.3f),
        Cloth("M46.9 -5.2a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFF0A0AA),
    ),
)

private fun headBoxer() = Piece(
    front = listOf(
        Cloth("M7 58Q12 77 34 77.6H66Q88 77 93 58", 0, stroke = 0xFF12583A, width = 3.6f),
        Cloth("M45.4 74.6H54.6a2.4 2.4 0 0 1 2.4 2.4V78.39999999999999a2.4 2.4 0 0 1 -2.4 2.4H45.4a2.4 2.4 0 0 1 -2.4 -2.4V77a2.4 2.4 0 0 1 2.4 -2.4Z", 0xFFFFFFFF, to = 0xFFD5DEEE, stroke = 0xFF0C4227, width = 1f),
        Cloth("M50 -8C80 -8 101 3 101 30V53Q101 64 92.6 64Q86.6 64 86.6 56V44A22 22 0 0 0 65 20.4H35A22 22 0 0 0 13.4 44V56Q13.4 64 7.4 64Q-1 64 -1 53V30C-1 3 20 -8 50 -8Z", 0xFF3DBB78, to = 0xFF177044, stroke = 0xFF0C4227, width = 1.4f),
        Cloth("M31 -5.4Q24 4 24 20.6M69 -5.4Q76 4 76 20.6", 0, stroke = 0xFF0C4227, width = 1.3f, alpha = 0.7f),
        Cloth("M27 2.6Q50 -4 73 2.6Q76.6 10 73 17.6Q50 13.6 27 17.6Q23.4 10 27 2.6Z", 0xFFFFFFFF, to = 0xFFD5DEEE, stroke = 0xFF0C4227, width = 1.1f),
        Cloth("M50 1.6L52.3 6L57.2 6.7L53.7 10.1L54.5 15L50 12.7L45.5 15L46.3 10.1L42.8 6.7L47.7 6Z", 0xFFF2B632),
        Cloth("M5.4 33H6.4a4 4 0 0 1 4 4V52a4 4 0 0 1 -4 4H5.4a4 4 0 0 1 -4 -4V37a4 4 0 0 1 4 -4Z", 0xFFFFFFFF, to = 0xFFD5DEEE, stroke = 0xFF0C4227, width = 1f),
        Cloth("M93.6 33H94.6a4 4 0 0 1 4 4V52a4 4 0 0 1 -4 4H93.6a4 4 0 0 1 -4 -4V37a4 4 0 0 1 4 -4Z", 0xFFFFFFFF, to = 0xFFD5DEEE, stroke = 0xFF0C4227, width = 1f),
        Cloth("M8 21Q12 9 20 3", 0, stroke = 0xFFB4F0CF, width = 2.2f, alpha = 0.85f),
    ),
)

private fun headJellaba() = Piece(
    front = listOf(
        Cloth("M50 -36C62 -22 80 -12 90 4C101 21 101 48 96 66Q93 76 84 81Q50 90 16 81Q7 76 4 66C-1 48 -1 21 10 4C20 -12 38 -22 50 -36ZM35 17A25 25 0 0 0 10 42V51A24 24 0 0 0 34 75H66A24 24 0 0 0 90 51V42A25 25 0 0 0 65 17Z", 0xFFFFFFFF, to = 0xFFE9E4D8, stroke = 0xFFC9C2B0, width = 1.2f),
        Cloth("M35 17A25 25 0 0 0 10 42V51A24 24 0 0 0 34 75H66A24 24 0 0 0 90 51V42A25 25 0 0 0 65 17Z", 0, stroke = 0xFFC79A3E, width = 2.2f),
        Cloth("M50 -34V16", 0, stroke = 0xFFC79A3E, width = 1.5f),
        Cloth("M24 -4Q36 -12 43 -21M76 -4Q64 -12 57 -21", 0, stroke = 0xFFD5CEBD, width = 1.5f),
    ),
)

private fun headCrown() = Piece(
    front = listOf(
        Cloth("M21 16L19 -7L27.5 3.5L34.5 -12L42 3L50 -20L58 3L65.5 -12L72.5 3.5L81 -7L79 16Z", 0xFFFFE48A, to = 0xFFE9A923, stroke = 0xFFA8781A, width = 1.8f),
        Cloth("M22.7 9.5H77.3a2.2 2.2 0 0 1 2.2 2.2V13.8a2.2 2.2 0 0 1 -2.2 2.2H22.7a2.2 2.2 0 0 1 -2.2 -2.2V11.7a2.2 2.2 0 0 1 2.2 -2.2Z", 0xFFD99A1E),
        Cloth("M46.8 12.7a3.2 3.2 0 1 0 6.4 0a3.2 3.2 0 1 0 -6.4 0Z", 0xFFE5384F),
        Cloth("M31.8 12.7a2.2 2.2 0 1 0 4.4 0a2.2 2.2 0 1 0 -4.4 0Z", 0xFF3D8BFF),
        Cloth("M63.8 12.7a2.2 2.2 0 1 0 4.4 0a2.2 2.2 0 1 0 -4.4 0Z", 0xFF2EC27E),
        Cloth("M16.5 -7.5a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0 -5 0Z", 0xFFFFF4D6),
        Cloth("M32 -12.5a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0 -5 0Z", 0xFFFFF4D6),
        Cloth("M47 -21a3 3 0 1 0 6 0a3 3 0 1 0 -6 0Z", 0xFFFFF4D6),
        Cloth("M63 -12.5a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0 -5 0Z", 0xFFFFF4D6),
        Cloth("M78.5 -7.5a2.5 2.5 0 1 0 5 0a2.5 2.5 0 1 0 -5 0Z", 0xFFFFF4D6),
    ),
)

private fun headTarbouche() = Piece(
    front = listOf(
        Cloth("M25 16L32 -20Q50 -17 68 -20L75 16Q50 21 25 16Z", 0xFFD8343C, to = 0xFF8C121B, across = true, stroke = 0xFF6E0E16, width = 1.6f),
        Cloth("M35.5 -23.5H64.5a3.5 3.5 0 0 1 3.5 3.5V-20a3.5 3.5 0 0 1 -3.5 3.5H35.5a3.5 3.5 0 0 1 -3.5 -3.5V-20a3.5 3.5 0 0 1 3.5 -3.5Z", 0xFFA3161F, stroke = 0xFF6E0E16, width = 1.4f),
        Cloth("M47.8 -20a2.2 2.2 0 1 0 4.4 0a2.2 2.2 0 1 0 -4.4 0Z", 0xFF111114),
        Cloth("M50 -20Q67 -23 71 -10L74.5 0", 0, stroke = 0xFF111114, width = 2.8f),
        Cloth("M71.1 0a3.4 3.4 0 1 0 6.8 0a3.4 3.4 0 1 0 -6.8 0Z", 0xFF111114),
        Cloth("M71.5 1L77.5 1L84 27L79 29L74.5 30L70 29L66 27Z", 0xFF141417),
        Cloth("M70.5 7L67.8 26M73 7L72.3 27M76 7L77 27M78.5 7L81.4 26", 0, stroke = 0xFF4A4A55, width = 0.9f, alpha = 0.8f),
    ),
)

private fun headLion() = Piece(
    back = listOf(
        Cloth("M77 52a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M72.64 71.09a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M60.43000000000001 86.4a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M42.79 94.9a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M23.21 94.9a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M5.57 86.4a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M-6.640000000000001 71.09a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M-11 52a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M-6.640000000000001 32.91a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M5.57 17.6a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M23.21 9.1a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M42.79 9.1a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M60.43000000000001 17.6a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF7A3E0E),
        Cloth("M72.64 32.91a17 17 0 1 0 34 0a17 17 0 1 0 -34 0Z", 0xFF9C5216),
        Cloth("M73.05 60.46a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M65.71 75.69a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M52.489999999999995 86.24a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M36 90a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M19.509999999999998 86.24a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M6.289999999999999 75.69a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M-1.0500000000000007 60.46a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M-1.0500000000000007 43.54a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M6.289999999999999 28.31a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M19.509999999999998 17.76a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M36 14a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M52.489999999999995 17.76a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M65.71 28.31a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M73.05 43.54a14 14 0 1 0 28 0a14 14 0 1 0 -28 0Z", 0xFFC2711C),
        Cloth("M11 6a11 11 0 1 0 22 0a11 11 0 1 0 -22 0Z", 0xFF7A3E0E),
        Cloth("M67 6a11 11 0 1 0 22 0a11 11 0 1 0 -22 0Z", 0xFF7A3E0E),
        Cloth("M16.5 6a5.5 5.5 0 1 0 11 0a5.5 5.5 0 1 0 -11 0Z", 0xFFF3C27A),
        Cloth("M72.5 6a5.5 5.5 0 1 0 11 0a5.5 5.5 0 1 0 -11 0Z", 0xFFF3C27A),
    ),
    front = listOf(
        Cloth("M36 10L42 -2L47 7L53 -5L58 7L64 -1L66 10Z", 0xFF9C5216),
    ),
)

private fun headStudent() = Piece(
    front = listOf(
        Cloth("M89.3 -5.3L95.92 -1.78L93.1 3.52L86.48 0Z", 0xFFFF8FB1),
        Cloth("M86.72 -0.45L93.34 3.07L91.69 6.17L85.07 2.64Z", 0xFFB9BEC8),
        Cloth("M85.07 2.64L91.69 6.17L80.43 27.36L73.81 23.83Z", 0xFFF6C334),
        Cloth("M73.81 23.83L80.43 27.36L72.89 33.54Z", 0xFFF0CDA0),
        Cloth("M72.96 30.75L75.17 31.92L72.89 33.54Z", 0xFF2A2A33),
        Cloth("M21.299999999999997 44a13 13 0 1 0 26 0a13 13 0 1 0 -26 0Z", 0, stroke = 0xFFE0A85A, width = 3f),
        Cloth("M52.7 44a13 13 0 1 0 26 0a13 13 0 1 0 -26 0Z", 0, stroke = 0xFFE0A85A, width = 3f),
        Cloth("M48.6 42.9H51.4", 0, stroke = 0xFFE0A85A, width = 2.8f),
    ),
)

private fun headEngineer() = Piece(
    front = listOf(
        Cloth("M14 15C14 -24 86 -24 86 15Z", 0xFFFFD84D, to = 0xFFE0A300, across = true, stroke = 0xFFB98A00, width = 1.6f),
        Cloth("M50 -14H50a4.5 4.5 0 0 1 4.5 4.5V10.5a4.5 4.5 0 0 1 -4.5 4.5H50a4.5 4.5 0 0 1 -4.5 -4.5V-9.5a4.5 4.5 0 0 1 4.5 -4.5Z", 0xFFFFE27A),
        Cloth("M8.75 12H91.25a3.75 3.75 0 0 1 3.75 3.75V15.75a3.75 3.75 0 0 1 -3.75 3.75H8.75a3.75 3.75 0 0 1 -3.75 -3.75V15.75a3.75 3.75 0 0 1 3.75 -3.75Z", 0xFFF2B300, stroke = 0xFFB98A00, width = 1.4f),
        Cloth("M26.5 -0.5L33.5 -4.5", 0, stroke = 0xFFFFFFFF, width = 4.6f, alpha = 0.45f),
    ),
)

private fun headMilitary() = Piece(
    front = listOf(
        Cloth("M20 10Q3 4 6 -7Q50 -22 94 -7Q97 4 80 10Z", 0xFF2A3049, to = 0xFF141826, stroke = 0xFF07080C, width = 1.6f),
        Cloth("M22 7H78a2 2 0 0 1 2 2V14a2 2 0 0 1 -2 2H22a2 2 0 0 1 -2 -2V9a2 2 0 0 1 2 -2Z", 0xFF0D0F16),
        Cloth("M19 15H81Q50 30 19 15Z", 0xFF2C2C33, to = 0xFF08080A),
        Cloth("M22.3 13.5H77.7a1.3 1.3 0 0 1 1.3 1.3V14.8a1.3 1.3 0 0 1 -1.3 1.3H22.3a1.3 1.3 0 0 1 -1.3 -1.3V14.8a1.3 1.3 0 0 1 1.3 -1.3Z", 0xFFE2B84E),
        Cloth("M42.5 0a7.5 7.5 0 1 0 15 0a7.5 7.5 0 1 0 -15 0Z", 0xFFE8C15A),
        Cloth("M45 0a5 5 0 1 0 10 0a5 5 0 1 0 -10 0Z", 0xFFC1272D),
        Cloth("M50 -3.4L50.94 -0.89L53.61 -0.77L51.52 0.89L52.23 3.47L50 2L47.77 3.47L48.48 0.89L46.39 -0.77L49.06 -0.89Z", 0xFF1E8A44),
    ),
)

private fun headHeadphones() = Piece(
    front = listOf(
        Cloth("M6 44A45 50 0 0 1 94 44", 0, stroke = 0xFF24242C, width = 8.5f),
        Cloth("M14 20A42 42 0 0 1 86 20", 0, stroke = 0xFF4A4A58, width = 2.5f),
        Cloth("M3 33H5a8 8 0 0 1 8 8V55a8 8 0 0 1 -8 8H3a8 8 0 0 1 -8 -8V41a8 8 0 0 1 8 -8Z", 0xFF34343F, to = 0xFF18181E, stroke = 0xFF0E0E12, width = 2f),
        Cloth("M4 40.5H4a4.5 4.5 0 0 1 4.5 4.5V51a4.5 4.5 0 0 1 -4.5 4.5H4a4.5 4.5 0 0 1 -4.5 -4.5V45a4.5 4.5 0 0 1 4.5 -4.5Z", 0, stroke = 0xFF8FE3FF, width = 2.2f, alpha = 0.9f),
        Cloth("M95 33H97a8 8 0 0 1 8 8V55a8 8 0 0 1 -8 8H95a8 8 0 0 1 -8 -8V41a8 8 0 0 1 8 -8Z", 0xFF34343F, to = 0xFF18181E, stroke = 0xFF0E0E12, width = 2f),
        Cloth("M96 40.5H96a4.5 4.5 0 0 1 4.5 4.5V51a4.5 4.5 0 0 1 -4.5 4.5H96a4.5 4.5 0 0 1 -4.5 -4.5V45a4.5 4.5 0 0 1 4.5 -4.5Z", 0, stroke = 0xFF8FE3FF, width = 2.2f, alpha = 0.9f),
    ),
)

private fun headSunglasses() = Piece(
    front = listOf(
        Cloth("M28.5 33.5H40.5a9 9 0 0 1 9 9V44.5a9 9 0 0 1 -9 9H28.5a9 9 0 0 1 -9 -9V42.5a9 9 0 0 1 9 -9Z", 0xFF1E1730, to = 0xFFE0775A, stroke = 0xFFE5BE5C, width = 2.2f),
        Cloth("M26.5 40.8L33.5 38", 0, stroke = 0xFFFFFFFF, width = 2.4f, alpha = 0.55f),
        Cloth("M59.5 33.5H71.5a9 9 0 0 1 9 9V44.5a9 9 0 0 1 -9 9H59.5a9 9 0 0 1 -9 -9V42.5a9 9 0 0 1 9 -9Z", 0xFF1E1730, to = 0xFFE0775A, stroke = 0xFFE5BE5C, width = 2.2f),
        Cloth("M57.5 40.8L64.5 38", 0, stroke = 0xFFFFFFFF, width = 2.4f, alpha = 0.55f),
        Cloth("M48.2 38H51.8a1.2 1.2 0 0 1 1.2 1.2V39.199999999999996a1.2 1.2 0 0 1 -1.2 1.2H48.2a1.2 1.2 0 0 1 -1.2 -1.2V39.2a1.2 1.2 0 0 1 1.2 -1.2Z", 0xFFE5BE5C),
    ),
)

private fun headWizard() = Piece(
    front = listOf(
        Cloth("M22 12L40 -22L47 -42L60 -36L56 -28L78 12Z", 0xFF4B3AA8, stroke = 0xFF2E2370, width = 1.8f),
        Cloth("M12.5 9H87.5a4.5 4.5 0 0 1 4.5 4.5V13.5a4.5 4.5 0 0 1 -4.5 4.5H12.5a4.5 4.5 0 0 1 -4.5 -4.5V13.5a4.5 4.5 0 0 1 4.5 -4.5Z", 0xFF3A2C8C),
        Cloth("M23 4.5H77a0 0 0 0 1 0 0V9.5a0 0 0 0 1 0 0H23a0 0 0 0 1 0 0V4.5a0 0 0 0 1 0 0Z", 0xFFE9B93A),
        Cloth("M37.8 -5a2.2 2.2 0 1 0 4.4 0a2.2 2.2 0 1 0 -4.4 0Z", 0xFFFFE48A),
        Cloth("M52.2 -12a2.8 2.8 0 1 0 5.6 0a2.8 2.8 0 1 0 -5.6 0Z", 0xFFFFE48A),
        Cloth("M60.2 0a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0 -3.6 0Z", 0xFFFFE48A),
        Cloth("M45.2 -24a1.8 1.8 0 1 0 3.6 0a1.8 1.8 0 1 0 -3.6 0Z", 0xFFFFE48A),
    ),
)

private fun headAstronaut() = Piece(
    front = listOf(
        Cloth("M37.5 4.5H62.5a32 32 0 0 1 32 32V43.5a32 32 0 0 1 -32 32H37.5a32 32 0 0 1 -32 -32V36.5a32 32 0 0 1 32 -32Z", 0xFFBFE6FF, alpha = 0.12f),
        Cloth("M37.5 4.5H62.5a32 32 0 0 1 32 32V43.5a32 32 0 0 1 -32 32H37.5a32 32 0 0 1 -32 -32V36.5a32 32 0 0 1 32 -32Z", 0, stroke = 0xFFE8ECF3, width = 5f),
        Cloth("M20 21L38 13", 0, stroke = 0xFFFFFFFF, width = 4.4f, alpha = 0.7f),
        Cloth("M86 -12H88.5a0 0 0 0 1 0 0V8a0 0 0 0 1 0 0H86a0 0 0 0 1 0 0V-12a0 0 0 0 1 0 0Z", 0xFFC9CFDA),
        Cloth("M83.7 -13a3.5 3.5 0 1 0 7 0a3.5 3.5 0 1 0 -7 0Z", 0xFFFF6B6B),
    ),
)

private fun outfitNinja() = Piece(
    body = listOf(
        Cloth("M4.7 44V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V44Q50 64 4.7 44Z", 0xFF524D9C, to = 0xFF332F63),
        Cloth("M22 66L56 87M78 66L44 87", 0, stroke = 0xFF8E89DC, width = 1.7f),
        Cloth("M25.6 66L59 86M74.4 66L41 86", 0, stroke = 0xFF24214A, width = 1.1f),
        Cloth("M9 77Q50 85.4 91 77Q87 83 81 85.4Q50 91 19 85.4Q13 83 9 77Z", 0xFF5FDCC0, to = 0xFF2FA88F, stroke = 0xFF1C6F60, width = 0.9f),
        Cloth("M15 81Q50 88 85 81", 0, stroke = 0xFF1C6F60, width = 0.9f, alpha = 0.7f),
    ),
    front = listOf(
        Cloth("M66 86L62 96.5L68.4 95L70 87ZM70 86L75 95.6L79.6 92.4L74 85Z", 0xFF4CC9AD, to = 0xFF25917B, stroke = 0xFF1C6F60, width = 0.8f),
        Cloth("M68.4 81.4H71.4a3 3 0 0 1 3 3V85.80000000000001a3 3 0 0 1 -3 3H68.4a3 3 0 0 1 -3 -3V84.4a3 3 0 0 1 3 -3Z", 0xFF7CEBD2, to = 0xFF34AF96, stroke = 0xFF1C6F60, width = 0.9f),
    ),
    arm = Arm(0xFF4A4590, 0xFF5FDCC0, 0),
    leg = Leg(0xFF403B80, 0.8f, 0xFF5FDCC0, 0xFF24214A, 0xFF15132E, true),
)

private fun outfitPirate() = Piece(
    body = listOf(
        Cloth("M25 60H75V86.8H25Z", 0xFFFBF6E8, to = 0xFFE2D9C3),
        Cloth("M25 73.4Q50 75.4 75 73.4M25 78Q50 80 75 78M25 82.6Q50 84.6 75 82.6", 0, stroke = 0xFF33507F, width = 2f),
        Cloth("M4.6 44V62.2C4.4 74 3 84 1 91.6Q14 95 28 92Q34 82 33 66Q14 58 4.6 44ZM95.4 44V62.2C95.6 74 97 84 99 91.6Q86 95 72 92Q66 82 67 66Q86 58 95.4 44Z", 0xFF268592, to = 0xFF15525C, stroke = 0xFF0C333A, width = 1.1f),
        Cloth("M33 68Q33.6 82 28 91M67 68Q66.4 82 72 91", 0, stroke = 0xFFE4B54A, width = 2f),
        Cloth("M23 76a1.6 1.6 0 1 0 3.2 0a1.6 1.6 0 1 0 -3.2 0Z", 0xFFF6D070),
        Cloth("M21.799999999999997 82.4a1.6 1.6 0 1 0 3.2 0a1.6 1.6 0 1 0 -3.2 0Z", 0xFFF6D070),
        Cloth("M73.80000000000001 76a1.6 1.6 0 1 0 3.2 0a1.6 1.6 0 1 0 -3.2 0Z", 0xFFF6D070),
        Cloth("M75 82.4a1.6 1.6 0 1 0 3.2 0a1.6 1.6 0 1 0 -3.2 0Z", 0xFFF6D070),
        Cloth("M7.6 80.6Q13 82.6 18 82M92.4 80.6Q87 82.6 82 82", 0, stroke = 0xFF0C333A, width = 1.2f),
        Cloth("M32 82.6Q50 85.4 68 82.6L70 89.4Q50 92 30 89.4Z", 0xFF4A2E1B, stroke = 0xFF26160B, width = 0.8f),
        Cloth("M45.6 81.8H54.400000000000006a2 2 0 0 1 2 2V89.2a2 2 0 0 1 -2 2H45.6a2 2 0 0 1 -2 -2V83.8a2 2 0 0 1 2 -2Z", 0xFF4A2E1B, stroke = 0xFFF2C552, width = 2.2f),
    ),
    arm = Arm(0xFF1F7480, 0xFFE4B54A, 0),
    leg = Leg(0xFFE9DFC8, 0.5f, 0, 0xFF5B3A22, 0xFF2E1B0E, false),
)

private fun outfitDuelist() = Piece(
    back = listOf(
        Cloth("M100 60L-18 94", 0, stroke = 0xFF5E3B24, width = 5.4f),
        Cloth("M100 60L-18 94", 0, stroke = 0xFF8A5A38, width = 3f),
        Cloth("M-11 92L-18 94", 0, stroke = 0xFFE8BC52, width = 5.4f),
        Cloth("M103 59L117 55", 0, stroke = 0xFF4B3A33, width = 4.4f),
        Cloth("M116.6 54.2a3 3 0 1 0 6 0a3 3 0 1 0 -6 0Z", 0xFFFFD978, stroke = 0xFF8F6518, width = 1f),
        Cloth("M99 50Q109 52 107.4 67Q100 65 99 50Z", 0xFFF0C75E, to = 0xFFB98526, stroke = 0xFF7D5814, width = 1f),
        Cloth("M106 62Q117 65 119 56", 0, stroke = 0xFFE8BC52, width = 1.9f),
        Cloth("M8 44C-6 56 -10 74 -9 88Q6 94 24 88V50Z", 0xFFA23A5E, to = 0xFF6B213D, stroke = 0xFF4C1429, width = 1.2f),
        Cloth("M-1 62Q-4 76 -2 88M6 66V89", 0, stroke = 0xFFD26C8E, width = 1.3f, alpha = 0.6f),
    ),
    body = listOf(
        Cloth("M4.7 46V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V46Q50 66 4.7 46Z", 0xFF5A5178, to = 0xFF383150),
        Cloth("M50 76V86.6", 0, stroke = 0xFF8C83AE, width = 1.2f),
        Cloth("M48.9 81a1.1 1.1 0 1 0 2.2 0a1.1 1.1 0 1 0 -2.2 0Z", 0xFFF0C75E),
        Cloth("M48.9 85a1.1 1.1 0 1 0 2.2 0a1.1 1.1 0 1 0 -2.2 0Z", 0xFFF0C75E),
        Cloth("M80 66L21 86", 0, stroke = 0xFF8A5A38, width = 5f),
        Cloth("M81 63.6L20 84M79 68.4L24 87", 0, stroke = 0xFFE8BC52, width = 0.9f),
        Cloth("M20 66Q22 75 29 73.6Q33 80 39 75.6Q45 81 50 76Q55 81 61 75.6Q67 80 71 73.6Q78 75 80 66Z", 0xFFFFFFFF, to = 0xFFE4E0D4, stroke = 0xFFB9B3A2, width = 1f),
    ),
    arm = Arm(0xFFF6F1E4, 0xFFA23A5E, 0),
    leg = Leg(0xFF3C3550, 0.45f, 0, 0xFF6B4227, 0xFF352012, false),
)

private fun outfitSamurai() = Piece(
    back = listOf(
        Cloth("M-2 62L112 93", 0, stroke = 0xFF10131F, width = 6.4f),
        Cloth("M-2 62L112 93", 0, stroke = 0xFF434B69, width = 4f),
        Cloth("M106 91.4L112 93", 0, stroke = 0xFFF0C05A, width = 5.4f),
        Cloth("M-24 56L-8 60.4", 0, stroke = 0xFFD9C9A2, width = 5.6f),
        Cloth("M-21.6 54.8L-19.6 59.2M-16.4 56.2L-14.4 60.6M-11.2 57.6L-9.2 62", 0, stroke = 0xFF2B3046, width = 1.4f),
        Cloth("M-3.4 56.4L-6 66.2", 0, stroke = 0xFFF0C05A, width = 3.2f),
    ),
    body = listOf(
        Cloth("M4.7 44V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V44Q50 64 4.7 44Z", 0xFF3A4058, to = 0xFF1E2233),
        Cloth("M12 72.4Q50 80 88 72.4M16 78.4Q50 85.4 84 78.4", 0, stroke = 0xFFC63C4D, width = 2.6f),
        Cloth("M26 72V84M38 74V86M50 75V87M62 74V86M74 72V84", 0, stroke = 0xFFF0C05A, width = 1.1f, alpha = 0.85f),
        Cloth("M14 82Q24 85 33 85.6L32 94Q21 93.4 11 90.6ZM35 85.8Q50 87 65 85.8L66 94.4Q50 95.6 34 94.4ZM67 85.6Q76 85 86 82L89 90.6Q79 93.4 68 94Z", 0xFFC63C4D, to = 0xFF8A2231, stroke = 0xFF470D17, width = 1f),
        Cloth("M13 88.4Q22 91 31.6 91.6M35 92Q50 93 65 92M68.4 91.6Q78 91 87 88.4", 0, stroke = 0xFFF0C05A, width = 1.1f),
    ),
    front = listOf(
        Cloth("M-7 45Q3 40 11 42V67Q2 70 -9 68Z M107 45Q97 40 89 42V67Q98 70 109 68Z", 0xFFC63C4D, to = 0xFF8A2231, stroke = 0xFF470D17, width = 1.2f),
        Cloth("M-7.4 52Q2 49 11 50M-8 60Q2 57.6 11 58.6M107.4 52Q98 49 89 50M108 60Q98 57.6 89 58.6", 0, stroke = 0xFFF0C05A, width = 1.3f),
    ),
    arm = Arm(0xFF2B3046, 0xFFF0C05A, 0),
    leg = Leg(0xFF2B3046, 0.7f, 0xFFC63C4D, 0xFFD8C08A, 0xFF7C6231, true),
)

private fun outfitBoxer() = Piece(
    body = listOf(
        Cloth("M6.6 71Q50 82 93.4 71Q89 86.8 70.7 88.4H29.3Q11 86.8 6.6 71Z", 0xFF33AD6C, to = 0xFF177044),
        Cloth("M6 69Q50 82 94 69L91.6 78Q50 89.6 8.4 78Z", 0xFF33283F, stroke = 0xFF150F1D, width = 1f),
        Cloth("M19 73.6H26a2 2 0 0 1 2 2V80a2 2 0 0 1 -2 2H19a2 2 0 0 1 -2 -2V75.6a2 2 0 0 1 2 -2Z", 0xFFF7CE62, to = 0xFFCB8D22, stroke = 0xFF7D5410, width = 1f),
        Cloth("M74 73.6H81a2 2 0 0 1 2 2V80a2 2 0 0 1 -2 2H74a2 2 0 0 1 -2 -2V75.6a2 2 0 0 1 2 -2Z", 0xFFF7CE62, to = 0xFFCB8D22, stroke = 0xFF7D5410, width = 1f),
    ),
    front = listOf(
        Cloth("M50 73.4L62.4 75.4L66 83.4L61 91L50 94.6L39 91L34 83.4L37.6 75.4Z", 0xFFFFDF80, to = 0xFFD49526, stroke = 0xFF7D5410, width = 1.3f),
        Cloth("M44.6 84.6a5.4 5.4 0 1 0 10.8 0a5.4 5.4 0 1 0 -10.8 0Z", 0xFFE5394B, stroke = 0xFF7D5410, width = 1f),
        Cloth("M47 82.8a1.4 1.4 0 1 0 2.8 0a1.4 1.4 0 1 0 -2.8 0Z", 0xFFFFB3BA),
        Cloth("M7 57Q11 62 8 68L1 70L-3 56Z M93 57Q89 62 92 68L99 70L103 56Z", 0xFFFFFFFF, stroke = 0xFFA9B2C6, width = 1f),
        Cloth("M2 54C6 60 6 68 1 73C-6 80 -20 78 -22 66C-24 53 -10 45 2 54ZM98 54C94 60 94 68 99 73C106 80 120 78 122 66C124 53 110 45 98 54Z", 0xFFF2505F, to = 0xFFB51F33, stroke = 0xFF6C0F1D, width = 1.3f),
        Cloth("M-3 60Q-9 57.6 -11 63Q-11 67.6 -5 68M103 60Q109 57.6 111 63Q111 67.6 105 68", 0, stroke = 0xFF6C0F1D, width = 1.3f),
        Cloth("M-18 62Q-16 56 -10.6 54.4M118 62Q116 56 110.6 54.4", 0, stroke = 0xFFFFB3BA, width = 1.8f, alpha = 0.85f),
    ),
    arm = Arm(0xFFE5394B, 0, 0),
    leg = Leg(0xFF33AD6C, 0.5f, 0xFFFFFFFF, 0xFFF4F6FB, 0xFFE5394B, false),
)

private fun outfitJellaba() = Piece(
    body = listOf(
        Cloth("M4.5 46V60Q4 78 0.5 92Q50 98.5 99.5 92Q96 78 95.5 60V46Q50 66 4.5 46Z", 0xFFFFFFFF, to = 0xFFE9E4D8, stroke = 0xFFC9C2B0, width = 1.2f),
        Cloth("M21 76Q19 86 16.5 92.5M79 76Q81 86 83.5 92.5", 0, stroke = 0xFFD5CEBD, width = 1.5f),
        Cloth("M36 70L50 79L64 70M50 79V95", 0, stroke = 0xFFC79A3E, width = 1.9f),
        Cloth("M48.5 82.5a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFC79A3E),
        Cloth("M48.5 86.5a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFC79A3E),
        Cloth("M48.5 90.5a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFC79A3E),
        Cloth("M1.4 90Q50 96.3 98.6 90", 0, stroke = 0xFFC79A3E, width = 1.3f, alpha = 0.8f),
    ),
    arm = Arm(0xFFF5F1E8, 0xFFE4DDCC, 0),
    leg = Leg(0, 1f, 0, 0xFFF2C230, 0xFFB98512, true),
)

private fun outfitMilitary() = Piece(
    front = listOf(
        Cloth("M5.5 70.5H94.5A24 24 0 0 1 70.5 86.1H29.5A24 24 0 0 1 5.5 70.5Z", 0xFF232A40, to = 0xFF141826),
        Cloth("M5.5 70.5H94.5a0 0 0 0 1 0 0V72.5a0 0 0 0 1 0 0H5.5a0 0 0 0 1 0 0V70.5a0 0 0 0 1 0 0Z", 0xFFE2B84E),
        Cloth("M48.1 74.5a1.9 1.9 0 1 0 3.8 0a1.9 1.9 0 1 0 -3.8 0Z", 0xFFF0C95A),
        Cloth("M48.1 81a1.9 1.9 0 1 0 3.8 0a1.9 1.9 0 1 0 -3.8 0Z", 0xFFF0C95A),
        Cloth("M88 56C86 84 48 84 40 72", 0, stroke = 0xFF151519, width = 4.2f),
        Cloth("M88 56C86 84 48 84 40 72", 0, stroke = 0xFFC8202C, width = 4.2f, dash = 4.6f),
        Cloth("M40 72H40a1.5 1.5 0 0 1 1.5 1.5V78.5a1.5 1.5 0 0 1 -1.5 1.5H40a1.5 1.5 0 0 1 -1.5 -1.5V73.5a1.5 1.5 0 0 1 1.5 -1.5Z", 0xFFE2B84E),
        Cloth("M1.7000000000000002 48H12.3a2.7 2.7 0 0 1 2.7 2.7V50.8a2.7 2.7 0 0 1 -2.7 2.7H1.7000000000000002a2.7 2.7 0 0 1 -2.7 -2.7V50.7a2.7 2.7 0 0 1 2.7 -2.7Z", 0xFFC8202C, stroke = 0xFFE2B84E, width = 1.2f),
        Cloth("M2.3 56.5H3.7a2.8 2.8 0 0 1 2.8 2.8V61.7a2.8 2.8 0 0 1 -2.8 2.8H2.3a2.8 2.8 0 0 1 -2.8 -2.8V59.3a2.8 2.8 0 0 1 2.8 -2.8Z", 0xFFF4F4F6, stroke = 0xFFC9C9D0, width = 0.8f),
        Cloth("M87.7 48H98.3a2.7 2.7 0 0 1 2.7 2.7V50.8a2.7 2.7 0 0 1 -2.7 2.7H87.7a2.7 2.7 0 0 1 -2.7 -2.7V50.7a2.7 2.7 0 0 1 2.7 -2.7Z", 0xFFC8202C, stroke = 0xFFE2B84E, width = 1.2f),
        Cloth("M96.3 56.5H97.7a2.8 2.8 0 0 1 2.8 2.8V61.7a2.8 2.8 0 0 1 -2.8 2.8H96.3a2.8 2.8 0 0 1 -2.8 -2.8V59.3a2.8 2.8 0 0 1 2.8 -2.8Z", 0xFFF4F4F6, stroke = 0xFFC9C9D0, width = 0.8f),
    ),
)

private fun outfitMedal() = Piece(
    front = listOf(
        Cloth("M40 68L49 68L53 82L47 82Z", 0xFF3B6FE0),
        Cloth("M60 68L51 68L47 82L53 82Z", 0xFFE24A4A),
        Cloth("M41.3 86a8.7 8.7 0 1 0 17.4 0a8.7 8.7 0 1 0 -17.4 0Z", 0xFFE9A923, stroke = 0xFFA8781A, width = 1.6f),
        Cloth("M50 79.5L51.7 83.95L56.47 84.2L52.76 87.2L54 91.8L50 89.2L46 91.8L47.24 87.2L43.53 84.2L48.3 83.95Z", 0xFFFFF0B8),
    ),
)

private fun outfitAstronaut() = Piece(
    back = listOf(
        Cloth("M6 20H94a10 10 0 0 1 10 10V72a10 10 0 0 1 -10 10H6a10 10 0 0 1 -10 -10V30a10 10 0 0 1 10 -10Z", 0xFFC9CFDA),
    ),
)
