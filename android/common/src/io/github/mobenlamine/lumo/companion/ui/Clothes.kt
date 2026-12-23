package io.github.mobenlamine.lumo.companion.ui

// Made by android/tools/clothes.mjs from the computer's qml/Clothes.js: change it there.

private val made = HashMap<String, Piece?>()

/** What Lumo wears on his head, by the computer's name for it; null for nothing, or for what this app doesn't know yet. */
internal fun headPiece(id: String): Piece? = made.getOrPut("head $id") {
    when (id) {
        "goku" -> headGoku()
        "naruto" -> headNaruto()
        "luffy" -> headLuffy()
        "zoro" -> headZoro()
        "zorowano" -> headZorowano()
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
        "goku" -> outfitGoku()
        "naruto" -> outfitNaruto()
        "luffy" -> outfitLuffy()
        "zoro" -> outfitZoro()
        "zorowano" -> outfitZorowano()
        "jellaba" -> outfitJellaba()
        "military" -> outfitMilitary()
        "medal" -> outfitMedal()
        "astronaut" -> outfitAstronaut()
        else -> null
    }
}

private fun headGoku() = Piece(
    back = listOf(
        Cloth("M14 30Q-2.02 24.04 -19 26Q-9.56 16.86 3 13Q-9.48 -1.10 -27 -8Q-7.38 -12.18 12 -7Q14.56 -26.48 8 -45Q26.72 -33.10 38 -14Q54.56 -30.12 62 -52Q68.44 -33.98 66 -15Q88.88 -22.20 106 -39Q101.20 -19.34 88 -4Q107.36 -0.94 126 -7Q113.90 6.48 97 13Q104.34 24.28 116 31Q100.88 34.10 86 30Z", 0xFF1B1B25, stroke = 0xFF3E3E52, width = 1.5f),
        Cloth("M17 -14Q15 -26 14 -33M62 -20Q63 -34 62 -41M84 -12Q92 -23 97 -28", 0, stroke = 0xFF4C4C66, width = 2f, alpha = 0.75f),
    ),
    front = listOf(
        Cloth("M4 29V28A25 25 0 0 1 29 2.6H71A25 25 0 0 1 96 28V29L96 29Q93.12 20.44 88 13Q85.05 21.06 80 28Q76.69 18.87 71 11Q66.98 18.70 61 25Q58.55 17.01 54 10Q50.40 20.70 44 30Q42.33 20.08 38 11Q33.98 18.70 28 25Q25.41 18.01 21 12Q17.55 20.13 12 27Q11.06 22.79 9 19Q7.20 24.35 4 29ZZ", 0xFF1B1B25),
        Cloth("M30 4.5Q38 1.5 46 1.5M58 1.5Q66 1.6 72 4.5", 0, stroke = 0xFF4C4C66, width = 2f, alpha = 0.75f),
    ),
)

private fun headNaruto() = Piece(
    back = listOf(
        Cloth("M10 34Q-1.23 30.43 -13 31Q-6.49 24.15 2 20Q-7.33 11.61 -19 7Q-6.86 2.75 6 3Q1.07 -9.76 -8 -20Q7.40 -17.61 21 -10Q25.43 -23.14 25 -37Q35.89 -28.12 43 -16Q51.34 -27.92 55 -42Q61.43 -29.22 63 -15Q75.12 -22.11 84 -33Q85.75 -20.41 83 -8Q97.54 -8.48 111 -14Q105.30 -2.65 96 6Q106.87 11.57 119 13Q109.22 18.89 98 21Q103.92 28.26 112 33Q101.09 35.48 90 34Z", 0xFFFFD23A, to = 0xFFF6B21C, stroke = 0xFFC98607, width = 1.5f),
        Cloth("M23 -14Q24 -24 25 -29M56 -20Q56 -29 56 -34M79 -14Q82 -22 83 -26", 0, stroke = 0xFFFFF0A8, width = 2.2f, alpha = 0.9f),
    ),
    front = listOf(
        Cloth("M4.4 25C5 12 16 2.4 29 2.4H71C84 2.4 95 12 95.6 25Q50 -4 4.4 25Z", 0xFFFFCB2E),
        Cloth("M31 4.5Q38 2.6 45 2.6", 0, stroke = 0xFFFFF0A8, width = 2.2f, alpha = 0.9f),
        Cloth("M4.2 29V27.5C4.6 21 7.4 15.6 11.5 11.4Q50 1.5 88.5 11.4C92.6 15.6 95.4 21 95.8 27.5V29Q50 14 4.2 29Z", 0xFF24479A, to = 0xFF1A3778),
        Cloth("M31 5.4H69a3 3 0 0 1 3 3V16.6a3 3 0 0 1 -3 3H31a3 3 0 0 1 -3 -3V8.4a3 3 0 0 1 3 -3Z", 0xFFDDE3EA, to = 0xFFA9B3C0, stroke = 0xFF69748A, width = 1.1f),
        Cloth("M49.4 13.1a1.9 1.9 0 1 1 1.9 -2.5a4.3 4.3 0 1 1 -7.4 3.1c-1.3 1.2 -2.7 2 -4.4 2.3c2.6 0.9 5.4 0.9 7.6 0M53.9 8.9L58.6 7.2L55.2 12", 0, stroke = 0xFF3A465C, width = 1.35f),
        Cloth("M30.3 12.5a0.9 0.9 0 1 0 1.8 0a0.9 0.9 0 1 0 -1.8 0Z", 0xFF69748A),
        Cloth("M67.89999999999999 12.5a0.9 0.9 0 1 0 1.8 0a0.9 0.9 0 1 0 -1.8 0Z", 0xFF69748A),
        Cloth("M17.6 50.5L25 52M17.4 55L25 55.6M18.8 59.4L25.6 58.8M82.4 50.5L75 52M82.6 55L75 55.6M81.2 59.4L74.4 58.8", 0, stroke = 0xFFFFB48F, width = 1.5f, alpha = 0.85f),
    ),
)

private fun headLuffy() = Piece(
    back = listOf(
        Cloth("M-18 9Q50 34 118 9Q50 -14 -18 9Z", 0xFFC98F33),
    ),
    front = listOf(
        Cloth("M4 31V28A25 25 0 0 1 29 2.6H71A25 25 0 0 1 96 28V31Q92 25 90 18L82 26.5L75 17L66 25L57 17L49 27L42 17L33 25L26 17L17 26.5L10 18Q8 25 4 31Z", 0xFF17171F),
        Cloth("M-18 9C-18 2 14 -3 50 -3S118 2 118 9S86 19.5 50 19.5S-18 16 -18 9Z", 0xFFFFD873, to = 0xFFE8AE42, stroke = 0xFFB07A24, width = 1.4f),
        Cloth("M13 6.5C10 -36 90 -36 87 6.5Q50 17 13 6.5Z", 0xFFFFE08A, to = 0xFFEDB94F, stroke = 0xFFB07A24, width = 1.4f),
        Cloth("M13 6.5Q12.4 -1 14.4 -7.6Q50 2.6 85.6 -7.6Q87.6 -1 87 6.5Q50 17 13 6.5Z", 0xFFDB3434, to = 0xFFB81F24),
        Cloth("M23 -14Q50 -6.5 77 -14M31 -20.6Q50 -15.4 69 -20.6M-8 10Q6 14.6 17 15.6M83 15.6Q97 14.4 108 10M38 -22.5V-3.5M50 -24V-2.6M62 -22.5V-3.5", 0, stroke = 0xFFB07A24, width = 1f, alpha = 0.5f),
        Cloth("M26 59.6H36.6M28.8 57.4V61.8M33.6 57.4V61.8", 0, stroke = 0xFFFFB48F, width = 1.5f),
    ),
)

private fun headZoro() = Piece(
    front = listOf(
        Cloth("M4 30V28C1 20 1 14 3 9L-1 5L8 2L6 -5L17 -4L19 -12L30 -7L37 -15L45 -8L55 -15L62 -7.5L73 -12L77 -4L88 -5.5L89 2L99 5L96 11C98.6 17 98 23 96 30Q93 21 87 16L79 20.5L72 14.5L62 20L52 14.5L41 20L31 14.5L21 20.5L13 16Q7 21 4 30Z", 0xFF6DBB55, to = 0xFF4A9440, stroke = 0xFF2C6A2C, width = 1.4f),
        Cloth("M24 -2L22 5M37 -8L36 0M50 -7V1M63 -5L65 2M77 0L80 6", 0, stroke = 0xFFA6E08B, width = 1.8f, alpha = 0.8f),
        Cloth("M96.5 34q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 42.5q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 51q3.2 4 0 8q-3.2 -4 0 -8Z", 0xFFFFD24A, stroke = 0xFFA87814, width = 0.8f),
    ),
)

private fun headZorowano() = Piece(
    back = listOf(
        Cloth("M44 2Q39.45 -8.05 33 -17Q35.40 -18.25 38 -19Q36.45 -28.75 33 -38Q39.45 -34.10 45 -29Q49.35 -37.15 52 -46Q55.35 -37.75 57 -29Q63.85 -31.85 70 -36Q67.35 -27.15 63 -19Q65.35 -17.25 68 -16Q63.40 -6.45 57 2Z", 0xFF5DAA48, stroke = 0xFF2C6A2C, width = 1.4f),
        Cloth("M45 -22L42 -30M52 -22L52 -36M59 -22L64 -30", 0, stroke = 0xFFA6E08B, width = 1.6f, alpha = 0.8f),
    ),
    front = listOf(
        Cloth("M46 -12H55a2.5 2.5 0 0 1 2.5 2.5V-8a2.5 2.5 0 0 1 -2.5 2.5H46a2.5 2.5 0 0 1 -2.5 -2.5V-9.5a2.5 2.5 0 0 1 2.5 -2.5Z", 0xFFF6F3EA, stroke = 0xFFB9B3A2, width = 0.9f),
        Cloth("M4 33V28A25 25 0 0 1 24 3.2Q36 -7.5 50 -7.5T76 3.2A25 25 0 0 1 96 28V33Q93 22 85 17L80 26L72 15.5L58 20L50 14L42 20L28 15.5L20 26L15 17Q7 22 4 33Z", 0xFF6DBB55, to = 0xFF4A9440, stroke = 0xFF2C6A2C, width = 1.4f),
        Cloth("M33 1Q41 -4 47 -5M53 -5Q60 -4 67 1M24 8Q32 1 36 0M76 8Q68 1 64 0", 0, stroke = 0xFFA6E08B, width = 1.6f, alpha = 0.7f),
        Cloth("M96.5 36q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 44.5q3.2 4 0 8q-3.2 -4 0 -8ZM96.5 53q3.2 4 0 8q-3.2 -4 0 -8Z", 0xFFFFD24A, stroke = 0xFFA87814, width = 0.8f),
        Cloth("M68.5 28Q65 44 63.5 60", 0, stroke = 0xFF0D0D13, width = 4.4f),
        Cloth("M68.5 28Q65 44 63.5 60", 0, stroke = 0xFFFFB48F, width = 2f),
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

private fun outfitGoku() = Piece(
    body = listOf(
        Cloth("M4.7 47V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V47Q50 67 4.7 47Z", 0xFFFF8A24, to = 0xFFEE6410),
        Cloth("M4.7 47Q50 67 95.3 47", 0, stroke = 0xFF23439F, width = 3.4f),
        Cloth("M31 66H69L50 81.5Z", 0xFF23439F),
        Cloth("M29.5 68L50 84L70.5 68", 0, stroke = 0xFFC44E0A, width = 1.8f),
        Cloth("M13.6 80.6Q50 85 86.4 80.6Q82 84.6 76 86.9H24Q18 84.6 13.6 80.6Z", 0xFF23439F),
        Cloth("M72.4 73.6a5.1 5.1 0 1 0 10.2 0a5.1 5.1 0 1 0 -10.2 0Z", 0xFFFFFFFF, stroke = 0xFF1B1B22, width = 0.9f),
        Cloth("M75.4 71.2H79.7M77.5 69.9V77M75 73.4H80M75.8 75.5H79.3", 0, stroke = 0xFF1B1B22, width = 0.95f),
    ),
    front = listOf(
        Cloth("M46 81.5h8v5h-8z", 0xFF1B3581),
        Cloth("M47 85L43.4 93.4h4L50 87ZM53 85L55 94.6l3.8 -1L55.4 85Z", 0xFF23439F),
    ),
    arm = Arm(0, 0xFF23439F, 0),
    leg = Leg(0xFFF36F16, 0.55f, 0, 0xFF23439F, 0xFFF2C84B, false),
)

private fun outfitNaruto() = Piece(
    body = listOf(
        Cloth("M4.7 44V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V44Q50 64 4.7 44Z", 0xFFFF9327, to = 0xFFF0730F),
        Cloth("M4.7 44V60Q17 71 29 74Q50 78 71 74Q83 71 95.3 60V44Q50 64 4.7 44Z", 0xFF24479A),
        Cloth("M27 67Q50 71 73 67L67 76.5Q50 82 33 76.5Z", 0xFFFBF9F2, stroke = 0xFFCFC9BA, width = 0.9f),
        Cloth("M50 73V86.5", 0, stroke = 0xFFFBF9F2, width = 2.6f),
        Cloth("M50 74V86.5", 0, stroke = 0xFF8E98AA, width = 1.1f),
        Cloth("M15.6 82.2Q50 86 84.4 82.2Q78 86.8 70.7 86.8H29.3Q22 86.8 15.6 82.2Z", 0xFF24479A),
        Cloth("M27.6 80.2a1.5 1.5 0 1 1 1.4 -2.1a3.3 3.3 0 1 1 -5.7 2", 0, stroke = 0xFFFBF9F2, width = 1.3f),
    ),
    arm = Arm(0xFFF9861E, 0xFF234899, 0),
    leg = Leg(0xFFF9861E, 0.72f, 0, 0xFF20418C, 0xFF141B33, true),
)

private fun outfitLuffy() = Piece(
    body = listOf(
        Cloth("M4.7 45V62.2A24.6 24.6 0 0 0 29.3 86.8H43Q38.5 78 42 66ZM95.3 45V62.2A24.6 24.6 0 0 1 70.7 86.8H57Q61.5 78 58 66Z", 0xFFE63B3B, to = 0xFFC22228),
        Cloth("M43 86.8Q38.5 78 42 66M57 86.8Q61.5 78 58 66", 0, stroke = 0xFF8F141B, width = 1.3f),
        Cloth("M61.1 74a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFFFD24A),
        Cloth("M61.7 79.4a1.5 1.5 0 1 0 3 0a1.5 1.5 0 1 0 -3 0Z", 0xFFFFD24A),
        Cloth("M20 83.3Q50 86 80 83.3Q75.5 86.8 70.7 87.6H29.3Q24.5 86.8 20 83.3Z", 0xFF3570C8),
    ),
    leg = Leg(0xFF3570C8, 0.45f, 0xFFF4F1E8, 0xFFC9954A, 0xFF8A5E25, true),
)

private fun outfitZoro() = Piece(
    back = listOf(
        Cloth("M2.06 59.94L113.86 90.88", 0, stroke = 0xFFBDB7A6, width = 6.4f),
        Cloth("M2.06 59.94L113.86 90.88", 0, stroke = 0xFFF7F4EC, width = 4.4f),
        Cloth("M-23.00 53.00L-1.80 58.87", 0, stroke = 0xFFF7F4EC, width = 5.4f),
        Cloth("M-20.11 53.80L-18.18 54.33M-14.33 55.40L-12.40 55.93M-8.54 57.00L-6.62 57.53", 0, stroke = 0xFFBDB7A6, width = 3.2f),
        Cloth("M-1.31 64.61L1.57 54.20", 0, stroke = 0xFFE0B040, width = 3.2f),
        Cloth("M-1.52 70.17L112.17 93.21", 0, stroke = 0xFF7A141C, width = 6.4f),
        Cloth("M-1.52 70.17L112.17 93.21", 0, stroke = 0xFFC22D36, width = 4.4f),
        Cloth("M-27.00 65.00L-5.44 69.37", 0, stroke = 0xFF8E1F28, width = 5.4f),
        Cloth("M-24.06 65.60L-22.10 65.99M-18.18 66.79L-16.22 67.19M-12.30 67.98L-10.34 68.38", 0, stroke = 0xFFE8A0A4, width = 3.2f),
        Cloth("M-4.55 75.06L-2.41 64.48", 0, stroke = 0xFFE0B040, width = 3.2f),
        Cloth("M0.81 80.11L115.98 94.00", 0, stroke = 0xFF101016, width = 6.4f),
        Cloth("M0.81 80.11L115.98 94.00", 0, stroke = 0xFF33333F, width = 4.4f),
        Cloth("M-25.00 77.00L-3.16 79.63", 0, stroke = 0xFF33333F, width = 5.4f),
        Cloth("M-22.02 77.36L-20.04 77.60M-16.06 78.08L-14.08 78.32M-10.11 78.80L-8.12 79.04", 0, stroke = 0xFF8C8CA0, width = 3.2f),
        Cloth("M-1.82 85.23L-0.53 74.51", 0, stroke = 0xFFE0B040, width = 3.2f),
    ),
    body = listOf(
        Cloth("M4.7 47V62.2A24.6 24.6 0 0 0 29.3 86.8H70.7A24.6 24.6 0 0 0 95.3 62.2V47Q50 67 4.7 47Z", 0xFFFFFFFF, to = 0xFFE7E4DA),
        Cloth("M38 68H62L50 78Z", 0xFFD97757),
        Cloth("M37 68L50 79L63 68", 0, stroke = 0xFFC9C5B7, width = 1.4f),
        Cloth("M9.5 74.5Q50 81.5 90.5 74.5Q84 83 76 86H24Q16 83 9.5 74.5Z", 0xFF4C9A43),
        Cloth("M12.5 78Q50 84.5 87.5 78M17.5 81.5Q50 87 82.5 81.5", 0, stroke = 0xFF2F6E2D, width = 1.1f),
        Cloth("M22 85.2Q50 87 78 85.2L70.7 88H29.3Z", 0xFF20302A),
    ),
    arm = Arm(0, 0, 0xFF1F4030),
    leg = Leg(0xFF20302A, 1f, 0, 0xFF101215, 0xFF34373D, false),
)

private fun outfitZorowano() = Piece(
    back = listOf(
        Cloth("M2.06 59.94L113.86 90.88", 0, stroke = 0xFFBDB7A6, width = 6.4f),
        Cloth("M2.06 59.94L113.86 90.88", 0, stroke = 0xFFF7F4EC, width = 4.4f),
        Cloth("M-23.00 53.00L-1.80 58.87", 0, stroke = 0xFFF7F4EC, width = 5.4f),
        Cloth("M-20.11 53.80L-18.18 54.33M-14.33 55.40L-12.40 55.93M-8.54 57.00L-6.62 57.53", 0, stroke = 0xFFBDB7A6, width = 3.2f),
        Cloth("M-1.31 64.61L1.57 54.20", 0, stroke = 0xFFE0B040, width = 3.2f),
        Cloth("M-1.52 70.17L112.17 93.21", 0, stroke = 0xFF7A141C, width = 6.4f),
        Cloth("M-1.52 70.17L112.17 93.21", 0, stroke = 0xFFC22D36, width = 4.4f),
        Cloth("M-27.00 65.00L-5.44 69.37", 0, stroke = 0xFF8E1F28, width = 5.4f),
        Cloth("M-24.06 65.60L-22.10 65.99M-18.18 66.79L-16.22 67.19M-12.30 67.98L-10.34 68.38", 0, stroke = 0xFFE8A0A4, width = 3.2f),
        Cloth("M-4.55 75.06L-2.41 64.48", 0, stroke = 0xFFE0B040, width = 3.2f),
        Cloth("M0.81 80.11L115.98 94.00", 0, stroke = 0xFF101016, width = 6.4f),
        Cloth("M0.81 80.11L115.98 94.00", 0, stroke = 0xFF33333F, width = 4.4f),
        Cloth("M-25.00 77.00L-3.16 79.63", 0, stroke = 0xFF33333F, width = 5.4f),
        Cloth("M-22.02 77.36L-20.04 77.60M-16.06 78.08L-14.08 78.32M-10.11 78.80L-8.12 79.04", 0, stroke = 0xFF8C8CA0, width = 3.2f),
        Cloth("M-1.82 85.23L-0.53 74.51", 0, stroke = 0xFFE0B040, width = 3.2f),
    ),
    body = listOf(
        Cloth("M12 60H88L86 92.5Q50 95.5 14 92.5Z", 0xFFFFFFFF, to = 0xFFE9E5DA),
        Cloth("M39 66H61L51 77Z", 0xFFD97757),
        Cloth("M37 66L55 82M63 66L45 82", 0, stroke = 0xFFCFC9BA, width = 1.6f),
        Cloth("M52 87L47 94", 0, stroke = 0xFFCFC9BA, width = 1.5f),
        Cloth("M20 79.5Q50 84 80 79.5V85.5Q50 90 20 85.5Z", 0xFF3560B4),
        Cloth("M20 82.5Q50 87 80 82.5", 0, stroke = 0xFF24478E, width = 1f),
        Cloth("M4.5 43V62Q4 78 1.5 91.5Q12 95.5 27 94Q32 82 27 66Q12 58 4.5 43ZM95.5 43V62Q96 78 98.5 91.5Q88 95.5 73 94Q68 82 73 66Q88 58 95.5 43Z", 0xFF276B50, to = 0xFF184534, stroke = 0xFF0F2E22, width = 1f),
        Cloth("M11.144 82a2.3560000000000003 2.3560000000000003 0 1 0 4.712000000000001 0a2.3560000000000003 2.3560000000000003 0 1 0 -4.712000000000001 0Z", 0xFFE5BE5C),
        Cloth("M17.34 82.00L19.70 82.00M16.61 84.26L18.52 85.64M14.69 85.66L15.42 87.90M12.31 85.66L11.58 87.90M10.39 84.26L8.48 85.64M9.66 82.00L7.30 82.00M10.39 79.74L8.48 78.36M12.31 78.34L11.58 76.10M14.69 78.34L15.42 76.10M16.61 79.74L18.52 78.36", 0, stroke = 0xFFE5BE5C, width = 1.1f),
        Cloth("M84.144 82a2.3560000000000003 2.3560000000000003 0 1 0 4.712000000000001 0a2.3560000000000003 2.3560000000000003 0 1 0 -4.712000000000001 0Z", 0xFFE5BE5C),
        Cloth("M90.34 82.00L92.70 82.00M89.61 84.26L91.52 85.64M87.69 85.66L88.42 87.90M85.31 85.66L84.58 87.90M83.39 84.26L81.48 85.64M82.66 82.00L80.30 82.00M83.39 79.74L81.48 78.36M85.31 78.34L84.58 76.10M87.69 78.34L88.42 76.10M89.61 79.74L91.52 78.36", 0, stroke = 0xFFE5BE5C, width = 1.1f),
    ),
    arm = Arm(0xFF1F5A43, 0xFF17442F, 0),
    leg = Leg(0, 1f, 0, 0xFFC9954A, 0xFF6E4A1E, true),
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
