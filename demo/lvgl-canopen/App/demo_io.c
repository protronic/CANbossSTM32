/**
 * Prozessabbild des Demo-IO (od/demo_io.eds). Das Board hat keine echten Ein- und
 * Ausgaenge fuer die Demo, deshalb:
 *
 *   0x2000 Ausgaenge 1..4      -> LED1..LED4 des Boards
 *   0x2002 Ausgangs-Bitmaske   <-> 0x2000 (Bit 0 = Ausgang 1), in beide Richtungen
 *   0x2003 Eingang D1          <- Taster USER, D2..D4 <- langsamer Zaehler
 *   0x2001 analoge Eingaenge   <- Dreiecksignale (-1000..1000), geglaettet mit 0x2103
 *   0x2100 Temperatur          <- einfaches Streckenmodell: der Sollwert 0x2101 wirkt als
 *                                 Stellgroesse (-1000..1000) auf eine traege Temperatur
 */
#include "demo_io.h"

#include "301/CO_ODinterface.h"
#include "OD.h"
#include "app_canopen.h"
#include "stm32h5f5j_discovery.h"

#define ANALOG_MAX         1000
#define COUNTER_PERIOD_MS  2000U

/* Streckenmodell der Temperatur: Ruhewert, Hub bei voller Stellgroesse, Zeitkonstante */
#define TEMPERATURE_IDLE_C  25.0f
#define TEMPERATURE_SPAN_C  50.0f
#define TEMPERATURE_TAU_MS  5000.0f

static const Led_TypeDef leds[OD_CNT_ARR_2000] = {LED1, LED2, LED3, LED4};

/* Periodendauer der Dreiecksignale der analogen Eingaenge in ms */
static const uint32_t analog_period_ms[OD_CNT_ARR_2001] = {4000U, 7000U, 11000U, 16000U};

static uint32_t time_ms;
static int32_t analog_filtered[OD_CNT_ARR_2001];
static uint8_t last_mask;

/* Dreieck von -ANALOG_MAX bis ANALOG_MAX */
static int32_t triangle(uint32_t now_ms, uint32_t period_ms)
{
    uint32_t phase = now_ms % period_ms;
    uint32_t half = period_ms / 2U;
    uint32_t rising = (phase < half) ? phase : (period_ms - phase);

    return (((int32_t)rising * 2 * ANALOG_MAX) / (int32_t)half) - ANALOG_MAX;
}

static uint8_t outputs_to_mask(void)
{
    uint8_t mask = 0;
    uint8_t i;

    for (i = 0; i < OD_CNT_ARR_2000; i++) {
        if (OD_RAM.x2000_digitaleAusgaenge[i]) {
            mask |= (uint8_t)(1U << i);
        }
    }
    return mask;
}

void demo_io_init(void)
{
    uint8_t i;

    for (i = 0; i < OD_CNT_ARR_2000; i++) {
        (void)BSP_LED_Init(leds[i]);
    }
    (void)BSP_PB_Init(BUTTON_USER, BUTTON_MODE_GPIO);
    last_mask = outputs_to_mask();
    OD_RAM.x2100_temperatur = TEMPERATURE_IDLE_C;
}

void demo_io_process(uint32_t elapsed_ms)
{
    bool_t outputs[OD_CNT_ARR_2000];
    bool button = (BSP_PB_GetState(BUTTON_USER) != 0);
    uint32_t counter;
    uint8_t mask;
    uint8_t i;

    time_ms += elapsed_ms;
    counter = time_ms / COUNTER_PERIOD_MS;

    app_canopen_od_lock();

    /* Ausgaenge und Bitmaske abgleichen: wer sich geaendert hat, gewinnt (Maske zuerst, sie kommt per SDO) */
    mask = OD_RAM.x2002_digitaleAusgaengeMaske;
    if (mask != last_mask) {
        for (i = 0; i < OD_CNT_ARR_2000; i++) {
            OD_RAM.x2000_digitaleAusgaenge[i] = ((mask >> i) & 1U) != 0U;
        }
    }
    mask = outputs_to_mask();
    OD_RAM.x2002_digitaleAusgaengeMaske = mask;
    last_mask = mask;
    for (i = 0; i < OD_CNT_ARR_2000; i++) {
        outputs[i] = OD_RAM.x2000_digitaleAusgaenge[i];
    }

    /* Digitale Eingaenge */
    OD_RAM.x2003_digitaleEingaenge[0] = button;
    for (i = 1; i < OD_CNT_ARR_2003; i++) {
        OD_RAM.x2003_digitaleEingaenge[i] = ((counter >> (i - 1U)) & 1U) != 0U;
    }

    /* Analoge Eingaenge: Tiefpass erster Ordnung mit der Filterzeit aus 0x2103 */
    for (i = 0; i < OD_CNT_ARR_2001; i++) {
        int32_t target = triangle(time_ms, analog_period_ms[i]);
        int32_t tau_ms = (int32_t)OD_PERSIST_COMM.x2103_filterzeitMs;
        int32_t step_ms = (int32_t)elapsed_ms;

        analog_filtered[i] += ((target - analog_filtered[i]) * step_ms) / (tau_ms + step_ms);
        OD_RAM.x2001_analogeEingaenge[i] = (int16_t)analog_filtered[i];
    }

    /* Temperatur: PT1-Glied, Endwert aus der Stellgroesse */
    {
        float32_t target = TEMPERATURE_IDLE_C
                           + (((float32_t)OD_RAM.x2101_sollwert * TEMPERATURE_SPAN_C) / (float32_t)ANALOG_MAX);
        float32_t step = (float32_t)elapsed_ms;

        OD_RAM.x2100_temperatur += ((target - OD_RAM.x2100_temperatur) * step) / (TEMPERATURE_TAU_MS + step);
    }

    app_canopen_od_unlock();

    for (i = 0; i < OD_CNT_ARR_2000; i++) {
        if (outputs[i]) {
            (void)BSP_LED_On(leds[i]);
        } else {
            (void)BSP_LED_Off(leds[i]);
        }
    }
}
