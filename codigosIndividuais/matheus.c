
#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <zephyr/device.h>
#include <zephyr/sys/atomic.h>

/* =========================================
 * CONFIGURACOES
 * ========================================= */

#define STACK_SIZE 1024

#define TEMPO_AMARELO_MS 1000
#define TEMPO_SEGURANCA_MS 200

/* =========================================
 * LED RGB INTEGRADO
 * ========================================= */

#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)

#if !DT_NODE_HAS_STATUS(LED0_NODE, okay)
#error "Alias led0 nao encontrado"
#endif

#if !DT_NODE_HAS_STATUS(LED1_NODE, okay)
#error "Alias led1 nao encontrado"
#endif

#if !DT_NODE_HAS_STATUS(LED2_NODE, okay)
#error "Alias led2 nao encontrado"
#endif

static const struct gpio_dt_spec led =
    GPIO_DT_SPEC_GET(LED0_NODE, gpios);

static const struct gpio_dt_spec led1 =
    GPIO_DT_SPEC_GET(LED1_NODE, gpios);

static const struct gpio_dt_spec led2 =
    GPIO_DT_SPEC_GET(LED2_NODE, gpios);

/* =========================================
 * GPIO B - LEDS EXTERNOS DOS PEDESTRES
 * ========================================= */

#define GPIOB_PORT DT_NODELABEL(gpiob)

static const struct device *gpio_b =
    DEVICE_DT_GET(GPIOB_PORT);

#define LED_PED_VERMELHO 0
#define LED_PED_VERDE    1

/* =========================================
 * GPIO D - SINAIS RECEBIDOS DO YURI
 * ========================================= */

#define GPIOD_PORT DT_NODELABEL(gpiod)

static const struct device *gpio_d =
    DEVICE_DT_GET(GPIOD_PORT);

/* ATENCAO: VERDE ALTERADO PARA PTD7 */

#define YURI_VERDE       7
#define YURI_AMARELO     3
#define YURI_VERMELHO    2
#define YURI_PED_VERM    0

/* =========================================
 * ESTADOS DOS SEMAFOROS
 * ========================================= */

#define CAR_VERDE       1
#define CAR_AMARELO     2
#define CAR_VERMELHO    3

#define PED_VERDE       1
#define PED_VERMELHO    2

atomic_t estado_carros = ATOMIC_INIT(CAR_VERMELHO);
atomic_t estado_pedestres = ATOMIC_INIT(PED_VERMELHO);

/* =========================================
 * SEMAFOROS DE SINCRONIZACAO
 * ========================================= */

K_SEM_DEFINE(verde, 0, 1);
K_SEM_DEFINE(amarelo, 0, 1);
K_SEM_DEFINE(vermelho, 0, 1);

K_SEM_DEFINE(vermelhoped, 0, 1);
K_SEM_DEFINE(verdeped, 0, 1);

/* =========================================
 * MUTEX
 * ========================================= */

K_MUTEX_DEFINE(mutex_rgb);
K_MUTEX_DEFINE(mutex_pedestres);

/* =========================================
 * THREAD: LED VERDE DOS VEICULOS
 * ========================================= */

void ledVerde(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        k_sem_take(&verde, K_FOREVER);

        k_mutex_lock(&mutex_rgb, K_FOREVER);

        if (atomic_get(&estado_carros) == CAR_VERDE) {
            gpio_pin_set_dt(&led, 1);
            gpio_pin_set_dt(&led1, 0);
            gpio_pin_set_dt(&led2, 0);

            printk("MEUS VEICULOS: VERDE\n");
        }

        k_mutex_unlock(&mutex_rgb);
    }
}

/* =========================================
 * THREAD: LED AMARELO DOS VEICULOS
 * ========================================= */

void ledAmarelo(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        k_sem_take(&amarelo, K_FOREVER);

        k_mutex_lock(&mutex_rgb, K_FOREVER);

        if (atomic_get(&estado_carros) == CAR_AMARELO) {
            gpio_pin_set_dt(&led, 1);
            gpio_pin_set_dt(&led1, 0);
            gpio_pin_set_dt(&led2, 1);

            printk("MEUS VEICULOS: AMARELO\n");
        }

        k_mutex_unlock(&mutex_rgb);
    }
}

/* =========================================
 * THREAD: LED VERMELHO DOS VEICULOS
 * ========================================= */

void ledVermelho(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        k_sem_take(&vermelho, K_FOREVER);

        k_mutex_lock(&mutex_rgb, K_FOREVER);

        if (atomic_get(&estado_carros) == CAR_VERMELHO) {
            gpio_pin_set_dt(&led, 0);
            gpio_pin_set_dt(&led1, 0);
            gpio_pin_set_dt(&led2, 1);

            printk("MEUS VEICULOS: VERMELHO\n");
        }

        k_mutex_unlock(&mutex_rgb);
    }
}

/* =========================================
 * THREAD: VERMELHO DOS PEDESTRES
 * ========================================= */

void ledVermelhoPed(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        k_sem_take(&vermelhoped, K_FOREVER);

        k_mutex_lock(&mutex_pedestres, K_FOREVER);

        if (atomic_get(&estado_pedestres) == PED_VERMELHO) {
            gpio_pin_set(gpio_b, LED_PED_VERMELHO, 1);
            gpio_pin_set(gpio_b, LED_PED_VERDE, 0);

            printk("MEUS PEDESTRES: VERMELHO\n");
        }

        k_mutex_unlock(&mutex_pedestres);
    }
}

/* =========================================
 * THREAD: VERDE DOS PEDESTRES
 * ========================================= */

void ledVerdePed(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    while (1) {
        k_sem_take(&verdeped, K_FOREVER);

        k_mutex_lock(&mutex_pedestres, K_FOREVER);

        if (atomic_get(&estado_pedestres) == PED_VERDE) {
            gpio_pin_set(gpio_b, LED_PED_VERMELHO, 0);
            gpio_pin_set(gpio_b, LED_PED_VERDE, 1);

            printk("MEUS PEDESTRES: VERDE\n");
        }

        k_mutex_unlock(&mutex_pedestres);
    }
}

/* =========================================
 * ATUALIZACAO DOS ESTADOS
 * ========================================= */

void atualizar_carros(int novo_estado)
{
    if (atomic_get(&estado_carros) == novo_estado) {
        return;
    }

    atomic_set(&estado_carros, novo_estado);

    if (novo_estado == CAR_VERDE) {
        k_sem_give(&verde);
    }
    else if (novo_estado == CAR_AMARELO) {
        k_sem_give(&amarelo);
    }
    else {
        k_sem_give(&vermelho);
    }
}

void atualizar_pedestres(int novo_estado)
{
    if (atomic_get(&estado_pedestres) == novo_estado) {
        return;
    }

    atomic_set(&estado_pedestres, novo_estado);

    if (novo_estado == PED_VERDE) {
        k_sem_give(&verdeped);
    }
    else {
        k_sem_give(&vermelhoped);
    }
}

/* =========================================
 * TRANSICAO DOS SEMAFOROS
 * ========================================= */

void aplicar_estados(int novo_carro, int novo_pedestre)
{
    int carro_atual = atomic_get(&estado_carros);
    int pedestre_atual = atomic_get(&estado_pedestres);

    if (novo_carro == CAR_VERDE) {

        if (pedestre_atual != PED_VERMELHO) {
            atualizar_pedestres(PED_VERMELHO);
            k_msleep(TEMPO_SEGURANCA_MS);
        }

        atualizar_carros(CAR_VERDE);

        return;
    }

    if (carro_atual == CAR_VERDE) {

        atualizar_pedestres(PED_VERMELHO);

        atualizar_carros(CAR_AMARELO);

        k_msleep(TEMPO_AMARELO_MS);

        atualizar_carros(CAR_VERMELHO);

        k_msleep(TEMPO_SEGURANCA_MS);
    }
    else if (carro_atual == CAR_AMARELO) {

        atualizar_carros(CAR_VERMELHO);

        k_msleep(TEMPO_SEGURANCA_MS);
    }

    atualizar_pedestres(novo_pedestre);
}

/* =========================================
 * THREAD: CONTROLE
 * ========================================= */

void controle(void *p1, void *p2, void *p3)
{
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);

    int candidato_carro = CAR_VERMELHO;
    int candidato_pedestre = PED_VERMELHO;

    int leituras_estaveis = 0;

    while (1) {

        /* Leitura dos quatro sinais do Yuri */

        int verde = gpio_pin_get(gpio_d, YURI_VERDE);
        int amarelo = gpio_pin_get(gpio_d, YURI_AMARELO);
        int vermelho = gpio_pin_get(gpio_d, YURI_VERMELHO);
        int ped_vermelho = gpio_pin_get(gpio_d, YURI_PED_VERM);

        if (verde < 0 || amarelo < 0 ||
            vermelho < 0 || ped_vermelho < 0) {

            printk("ERRO: leitura dos sinais!\n");

            aplicar_estados(CAR_VERMELHO, PED_VERMELHO);

            leituras_estaveis = 0;

            k_msleep(50);
            continue;
        }

        int novo_carro = CAR_VERMELHO;
        int novo_pedestre = PED_VERMELHO;

        /*
         * PRIORIDADE 1:
         * Pedestres do Yuri verdes.
         */

        if (ped_vermelho == 0) {

            novo_carro = CAR_VERMELHO;
            novo_pedestre = PED_VERDE;
        }

        /*
         * PRIORIDADE 2:
         * Carros do Yuri verdes.
         */

        else if (verde == 1 &&
                 amarelo == 0 &&
                 vermelho == 0) {

            novo_carro = CAR_VERMELHO;
            novo_pedestre = PED_VERDE;
        }

        /*
         * PRIORIDADE 3:
         * Carros do Yuri amarelos.
         */

        else if (amarelo == 1 &&
                 verde == 0 &&
                 vermelho == 0) {

            novo_carro = CAR_VERMELHO;
            novo_pedestre = PED_VERMELHO;
        }

        /*
         * PRIORIDADE 4:
         * Carros do Yuri vermelhos e
         * pedestres do Yuri vermelhos.
         */

        else if (vermelho == 1 &&
                 verde == 0 &&
                 amarelo == 0 &&
                 ped_vermelho == 1) {

            novo_carro = CAR_VERDE;
            novo_pedestre = PED_VERMELHO;
        }

        /*
         * Combinacao desconhecida:
         * todos ficam vermelhos.
         */

        else {

            novo_carro = CAR_VERMELHO;
            novo_pedestre = PED_VERMELHO;
        }

        /* Filtro de tres leituras estaveis */

        if (novo_carro == candidato_carro &&
            novo_pedestre == candidato_pedestre) {

            leituras_estaveis++;

        } else {

            candidato_carro = novo_carro;
            candidato_pedestre = novo_pedestre;

            leituras_estaveis = 1;
        }

        if (leituras_estaveis >= 3) {

            aplicar_estados(novo_carro, novo_pedestre);

            leituras_estaveis = 0;
        }

        printk("YURI: VERDE=%d AMARELO=%d VERMELHO=%d "
               "PED_VERMELHO=%d\n",
               verde, amarelo, vermelho, ped_vermelho);

        k_msleep(50);
    }
}

/* =========================================
 * DEFINICAO DAS THREADS
 * ========================================= */

K_THREAD_DEFINE(a_tid, STACK_SIZE, ledVerde,
                NULL, NULL, NULL, 5, 0, K_FOREVER);

K_THREAD_DEFINE(b_tid, STACK_SIZE, ledVermelho,
                NULL, NULL, NULL, 5, 0, K_FOREVER);

K_THREAD_DEFINE(c_tid, STACK_SIZE, ledAmarelo,
                NULL, NULL, NULL, 5, 0, K_FOREVER);

K_THREAD_DEFINE(d_tid, STACK_SIZE, ledVermelhoPed,
                NULL, NULL, NULL, 4, 0, K_FOREVER);

K_THREAD_DEFINE(e_tid, STACK_SIZE, ledVerdePed,
                NULL, NULL, NULL, 4, 0, K_FOREVER);

K_THREAD_DEFINE(f_tid, STACK_SIZE, controle,
                NULL, NULL, NULL, 2, 0, K_FOREVER);

/* =========================================
 * MAIN
 * ========================================= */

void main(void)
{
    int ret;

    if (!device_is_ready(gpio_b)) {
        printk("Erro: GPIO B nao esta pronto!\n");
        return;
    }

    if (!device_is_ready(gpio_d)) {
        printk("Erro: GPIO D nao esta pronto!\n");
        return;
    }

    if (!gpio_is_ready_dt(&led) ||
        !gpio_is_ready_dt(&led1) ||
        !gpio_is_ready_dt(&led2)) {

        printk("Erro: LED RGB nao esta pronto!\n");
        return;
    }

    /* Configura LED RGB */

    ret = gpio_pin_configure_dt(&led, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return;

    ret = gpio_pin_configure_dt(&led1, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return;

    ret = gpio_pin_configure_dt(&led2, GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return;

    /* Configura entradas do Yuri */

    ret = gpio_pin_configure(gpio_d, YURI_VERDE,
                             GPIO_INPUT | GPIO_PULL_DOWN);
    if (ret < 0) return;

    ret = gpio_pin_configure(gpio_d, YURI_AMARELO,
                             GPIO_INPUT | GPIO_PULL_DOWN);
    if (ret < 0) return;

    ret = gpio_pin_configure(gpio_d, YURI_VERMELHO,
                             GPIO_INPUT | GPIO_PULL_DOWN);
    if (ret < 0) return;

    ret = gpio_pin_configure(gpio_d, YURI_PED_VERM,
                             GPIO_INPUT | GPIO_PULL_DOWN);
    if (ret < 0) return;

    /* Configura LEDs externos dos pedestres */

    ret = gpio_pin_configure(gpio_b, LED_PED_VERMELHO,
                             GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return;

    ret = gpio_pin_configure(gpio_b, LED_PED_VERDE,
                             GPIO_OUTPUT_INACTIVE);
    if (ret < 0) return;

    /* Estado inicial */

    gpio_pin_set_dt(&led, 0);
    gpio_pin_set_dt(&led1, 0);
    gpio_pin_set_dt(&led2, 1);

    gpio_pin_set(gpio_b, LED_PED_VERMELHO, 1);
    gpio_pin_set(gpio_b, LED_PED_VERDE, 0);

    printk("=================================\n");
    printk("SEMAFORO DO MATHEUS INICIADO!\n");
    printk("SINAL VERDE RECEBIDO PELO PTD7\n");
    printk("Aguardando sinais do Yuri...\n");
    printk("=================================\n");

    /* Inicia threads dos LEDs */

    k_thread_start(a_tid);
    k_thread_start(b_tid);
    k_thread_start(c_tid);
    k_thread_start(d_tid);
    k_thread_start(e_tid);

    k_sem_give(&vermelho);
    k_sem_give(&vermelhoped);

    /* Inicia thread de controle */

    k_thread_start(f_tid);
}
