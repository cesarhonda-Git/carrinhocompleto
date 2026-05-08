#include <zephyr/kernel.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/sys/printk.h>
#include <pwm_z42.h>                // Biblioteca personalizada com funções de controle do TPM (Timer/PWM Module)
#include <ultrassom.h>


#define GPIO_NODE DT_NODELABEL(gpioe)
#define SLEEP_TIME_MS 3 //intervalo de 1 segundo
#define ULTRADIST 26.3


// Define o LED usando Device Tree
#define LED0_NODE DT_ALIAS(led0)
#define LED1_NODE DT_ALIAS(led1)
#define LED2_NODE DT_ALIAS(led2)




// Verifica se o LED está definido no Device Tree
#if DT_NODE_HAS_STATUS(LED0_NODE, okay)
static const struct gpio_dt_spec led_verde = GPIO_DT_SPEC_GET(LED0_NODE, gpios);
#else
#error "Unsupported board: led0 devicetree alias is not defined"
#endif


#if DT_NODE_HAS_STATUS(LED1_NODE, okay)
static const struct gpio_dt_spec led_azul = GPIO_DT_SPEC_GET(LED1_NODE, gpios);
#else
#error "Unsupported board: led1 devicetree alias is not defined"
#endif


#if DT_NODE_HAS_STATUS(LED2_NODE, okay)
static const struct gpio_dt_spec led_vermelho = GPIO_DT_SPEC_GET(LED2_NODE, gpios);
#else
#error "Unsupported board: led2 devicetree alias is not defined"
#endif




const struct device *gpioa_dev = DEVICE_DT_GET(DT_NODELABEL(gpioa)); //devise tree
const struct device *gpiob_dev = DEVICE_DT_GET(DT_NODELABEL(gpiob));






// Define o valor do registrador MOD do TPM para configurar o período do PWM
#define TPM_MODULE 1000         // Define a frequência do PWM fpwm = (TPM_CLK / (TPM_MODULE * PS))
// Valores de duty cycle correspondentes a diferentes larguras de pulso
uint16_t duty_100 = 0;
uint16_t duty_90 = TPM_MODULE/10;
uint16_t duty_75 = TPM_MODULE/4;
uint16_t duty_60 = TPM_MODULE/10 * 4;
uint16_t duty_50  = TPM_MODULE/2;       // 50% de duty cycle (meio brilho)
uint16_t duty_45  = TPM_MODULE/100 * 45;
uint16_t duty_40 = TPM_MODULE/10 * 6;
uint16_t duty_35 = TPM_MODULE/100 *65;
uint16_t duty_33 = TPM_MODULE/1000 * 649;
uint16_t duty_30 = TPM_MODULE/10 *7;
uint16_t duty_25 = TPM_MODULE/4 *3;
uint16_t duty_20 = TPM_MODULE/10 * 8;
uint16_t duty_22 = TPM_MODULE/1000 * 799;
uint16_t duty_15 = TPM_MODULE/100 * 85;
uint16_t duty_10 = TPM_MODULE/10 * 9;
uint16_t duty_5 = TPM_MODULE/100 * 95;
uint16_t duty_3 = TPM_MODULE/100 * 97;
uint16_t duty_2 = TPM_MODULE/1000 * 999;
uint16_t duty_0 = TPM_MODULE;


//Parte do sensor infravermelho




void main(void)
{


    //Led config
        int ret;


    // Verifica se o device está pronto
    if (!gpio_is_ready_dt(&led_verde)) {
        printk("Error: LED device %s is not ready\n", led_verde.port->name);
        return;
    }


if (!gpio_is_ready_dt(&led_azul)) {
        printk("Error: LED device %s is not ready\n", led_azul.port->name);
        return;
    }


    if (!gpio_is_ready_dt(&led_vermelho)) {
        printk("Error: LED device %s is not ready\n", led_vermelho.port->name);
        return;
    }


    // Configura o pino como saída
    ret = gpio_pin_configure_dt(&led_verde, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure LED pin\n", ret);
        return;
    }


    printk("LED blinking on %s pin %d\n", led_verde.port->name, led_verde.pin);




    ret = gpio_pin_configure_dt(&led_azul, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure LED pin\n", ret);
        return;
    }


    printk("LED blinking on %s pin %d\n", led_azul.port->name, led_azul.pin);


   
    ret = gpio_pin_configure_dt(&led_vermelho, GPIO_OUTPUT_ACTIVE);
    if (ret < 0) {
        printk("Error %d: failed to configure LED pin\n", ret);
        return;
    }


    //Maquina de estado
    typedef enum {direita,esquerda,frente,parede, acdir, aces} ESTADO;
    ESTADO MUVATUAL = frente;
    ESTADO MUVANTES = frente;
    //Parte motor PWM
        int ondi = 1, ones = 2;
    // Inicializa o módulo TPM2 com:
    // - base do TPMx
    // - fonte de clock PLL/FLL (TPM_CLK)
    // - valor do registrador MOD
    // - tipo de clock (TPM_CLK)
    // - prescaler de 1 a 128 (PS)
    // - modo de operação EDGE_PWM
    pwm_tpm_Init(TPM0, TPM_PLLFLL, TPM_MODULE, TPM_CLK, PS_32, EDGE_PWM);


    // Inicializa o canal 0 do TPM0 para gerar sinal PWM na porta GPIOB_18
    // - modo TPM_PWM_H (nível alto durante o pulso)
    pwm_tpm_Ch_Init(TPM0, ondi, TPM_PWM_H, GPIOA, 4); //enab direita
    pwm_tpm_Ch_Init(TPM0, ones, TPM_PWM_H, GPIOA, 5); //enab esquerda


    gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
    gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
    gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
    gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA


    const struct device *input_dev = DEVICE_DT_GET(GPIO_NODE);
    const gpio_pin_t pind = 29; // PTE20
    const gpio_pin_t pinf = 31;
    const gpio_pin_t pine = 30;
    int retd, retf, rete, vald, valf, vale;


    if (!device_is_ready(input_dev)) {
        printk("Erro: Dispositivo GPIO nao esta pronto\n");
        return;
    }


    retd = gpio_pin_configure(input_dev, pind, GPIO_INPUT);
    retf = gpio_pin_configure(input_dev, pinf, GPIO_INPUT);
    rete = gpio_pin_configure(input_dev, pine, GPIO_INPUT);


    ultrassonico_init();


    uint16_t TPM = 0;


    //uint16_t passou = 0;
    while (1) {
    //Co'digo de verdade


    uint16_t flag = 0;


    switch(MUVATUAL){
        case frente:
        // Cor do led: verde
        gpio_pin_set_dt(&led_verde, 1);
        gpio_pin_set_dt(&led_azul, 0);
        gpio_pin_set_dt(&led_vermelho, 0);


        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);


        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }


        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA
        // Aumentar potencia
        if (valf == 1){
        pwm_tpm_CnV(TPM0, ondi, duty_20);
        pwm_tpm_CnV(TPM0, ones, duty_22);
        k_msleep(1);    
        }
       
        else if (valf == 1 && vald == 1 && vale == 1){
        pwm_tpm_CnV(TPM0, ondi, duty_20);
        pwm_tpm_CnV(TPM0, ones, duty_22);
        k_msleep(1);    
        }
       
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }


        else if((vald == 0 && vale == 0 && MUVANTES == direita && valf == 0) || ( valf == 0 && MUVANTES == aces)){
        MUVATUAL = acdir;
        break;    
        }
        else if((vald == 0 && vale == 0 && MUVANTES == esquerda && valf == 0) || ( valf == 0 && MUVANTES == acdir)){
        MUVATUAL = aces;
        break;    
        }
        else{
        pwm_tpm_CnV(TPM0, ondi, duty_20);
        pwm_tpm_CnV(TPM0, ones, duty_22);
        k_msleep(1);
        }    
        //ifs padroes
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = frente;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 1) {
            MUVATUAL = frente;
            break;
            }
        if (vald == 0 && vale == 0) {
            MUVATUAL = frente;
            break;
            }


        case direita:
        TPM = 0;
        // Cor do led: amarelo
        gpio_pin_set_dt(&led_verde, 1);
        gpio_pin_set_dt(&led_azul, 0);
        gpio_pin_set_dt(&led_vermelho, 1);
        //Consertar curva suave quando detecta linha no meio e direita
        //Fazer curva gradual
        if(valf == 1){ //Detecta fita
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_ACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_INACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA
        pwm_tpm_CnV(TPM0, ondi, duty_0);
        pwm_tpm_CnV(TPM0, ones, duty_40);
        k_msleep(SLEEP_TIME_MS);
        }
        else if (valf == 0){ //Nao detecta fita
        //Girar
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_ACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_INACTIVE);  //IN 2 ESQUERDA obs inactive
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA
       
        pwm_tpm_CnV(TPM0, ondi, duty_0);
        pwm_tpm_CnV(TPM0, ones, duty_40);
        k_msleep(SLEEP_TIME_MS);
        }
        //ifs padroes
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = direita;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            MUVANTES = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            MUVANTES = direita;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
        if (vald == 1 && vale == 1 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = direita;
            //passou++;
            break;
            }
        if (vald == 1 && vale == 1 && valf == 0) {
            MUVATUAL = frente;
            MUVANTES = direita;
            break;
            }
       
        if (vald == 0 && vale == 0) {
            MUVATUAL = frente;
            MUVANTES = direita;
            break;
            }


        case esquerda:
        TPM = 0;
        // Cor do led: rosa
        gpio_pin_set_dt(&led_verde, 0);
        gpio_pin_set_dt(&led_azul, 1);
        gpio_pin_set_dt(&led_vermelho, 1);
       
        //Consertar curva suave quando detecta linha no meio e esquerda
        //Fazer curva gradual
        if(valf == 1){ //Detecta fita
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_ACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_INACTIVE);   //IN 4 DIREITA
       
        pwm_tpm_CnV(TPM0, ondi, duty_60);
        pwm_tpm_CnV(TPM0, ones, duty_0);
        k_msleep(SLEEP_TIME_MS);
        }
        else if (valf == 0){ //Nao detecta fita
        //Girar
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_ACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_INACTIVE);   //IN 4 DIREITA OBS inactive
       
        pwm_tpm_CnV(TPM0, ondi, duty_50);
        pwm_tpm_CnV(TPM0, ones, duty_0);
        k_msleep(SLEEP_TIME_MS);
        }
        //ifs padroes
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = esquerda;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            MUVANTES = esquerda;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            MUVANTES = esquerda;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
        if (vald == 1 && vale == 1 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = esquerda;
            //passou++;
            break;
            }
        if (vald == 1 && vale == 1 && valf == 0) {
            MUVATUAL = frente;
            MUVANTES = esquerda;
            break;
            }
        case acdir:


        // Cor do led: amarelo
        gpio_pin_set_dt(&led_verde, 1);
        gpio_pin_set_dt(&led_azul, 0);
        gpio_pin_set_dt(&led_vermelho, 1);
       
        // Retificar a direita
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }


        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA
       
        pwm_tpm_CnV(TPM0, ondi, duty_0);
        pwm_tpm_CnV(TPM0, ones, duty_15);
        k_msleep(1);
       
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = acdir;
            break;
            }
       
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            MUVANTES = acdir;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            MUVANTES = acdir;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
       
        if (vald == 1 && vale == 1 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = acdir;
           // passou++;
            break;
            }
        if (vald == 1 && vale == 1 && valf == 0) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
       
        if (vald == 0 && vale == 0 && valf == 0) {
            MUVATUAL = aces;
            MUVANTES = acdir;
            break;
            }
        if (vald == 0 && vale == 0 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            break;
            }
        case aces:
        // Cor do led: branco
        gpio_pin_set_dt(&led_verde, 1);
        gpio_pin_set_dt(&led_azul, 1);
        gpio_pin_set_dt(&led_vermelho, 1);
       
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_INACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_ACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_INACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_ACTIVE);   //IN 4 DIREITA
       
        pwm_tpm_CnV(TPM0, ondi, duty_15);
        pwm_tpm_CnV(TPM0, ones, duty_0);
        k_msleep(1);


       
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = aces;
            break;
            }
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            MUVANTES = aces;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            MUVANTES = aces;
            break;
            }
        valf = gpio_pin_get(input_dev, pinf);
       
        if (vald == 1 && vale == 1 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            //passou++;
            break;
            }
        if (vald == 1 && vale == 1 && valf == 0) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            break;
            }
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
       
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }
        if (vald == 0 && vale == 0 && valf == 0) {
            MUVATUAL = aces;
            MUVANTES = aces;
            break;
            }
        if (vald == 0 && vale == 0 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = aces;
            break;
            }
        case parede:
        //passou = 0;
       
        // Cor do led: vermelho
        gpio_pin_set_dt(&led_verde, 0);
        gpio_pin_set_dt(&led_azul, 0);
        gpio_pin_set_dt(&led_vermelho, 1);
       
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        /*
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            break;
            }

        */
        if (ultrassonico_ler() < 25.5){
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_ACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_INACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_ACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_INACTIVE);   //IN 4 DIREITA
        pwm_tpm_CnV(TPM0, ondi, duty_35);
        pwm_tpm_CnV(TPM0, ones, duty_33);
        TPM++;
        k_msleep(1);
        }
        if (ultrassonico_ler() < 26.3 && ultrassonico_ler() > 25.5){
        gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_ACTIVE);//IN 1 ESQUERDA
        gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_INACTIVE);  //IN 2 ESQUERDA
        gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_ACTIVE); //IN 3 DIREITA
        gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_INACTIVE);   //IN 4 DIREITA
        pwm_tpm_CnV(TPM0, ondi, duty_100);
        pwm_tpm_CnV(TPM0, ones, duty_100);
        k_msleep(1);
        }
        else if (ultrassonico_ler() > 26.3){
        MUVATUAL = frente;
        MUVANTES = parede;
        }
        //ifs padroes
        if (ultrassonico_ler() < ULTRADIST && flag == 0) {
            MUVATUAL = parede;
            MUVANTES = parede;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
        valf = gpio_pin_get(input_dev, pinf);
        if (vald == 1 && vale == 0) {
            MUVATUAL = direita;
            MUVANTES = parede;
            break;
            }
        if (vald == 0 && vale == 1) {
            MUVATUAL = esquerda;
            MUVANTES = parede;
            break;
            }
        valf = gpio_pin_get(input_dev, pinf);
       
        if (vald == 1 && vale == 1 && valf == 1) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            //passou++;
            break;
            }
        if (vald == 1 && vale == 1 && valf == 0) {
            MUVATUAL = frente;
            MUVANTES = acdir;
            break;
            }
        vald = gpio_pin_get(input_dev, pind);
        vale = gpio_pin_get(input_dev, pine);
       
        if (vald == 0 && vale == 0) {
            MUVATUAL = frente;
            MUVANTES = parede;
            break;
            }
    }


    }


}


/* Parte do Motor PWM


#define SLEEP_TIME_MS 1000 //intervalo de 1 segundo


const struct device *gpioa_dev = DEVICE_DT_GET(DT_NODELABEL(gpioa)); //devise tree
const struct device *gpiob_dev = DEVICE_DT_GET(DT_NODELABEL(gpiob));






// Define o valor do registrador MOD do TPM para configurar o período do PWM
#define TPM_MODULE 1000         // Define a frequência do PWM fpwm = (TPM_CLK / (TPM_MODULE * PS))
// Valores de duty cycle correspondentes a diferentes larguras de pulso
uint16_t duty_100 = 0;
uint16_t duty_75 = TPM_MODULE/4;
uint16_t duty_50  = TPM_MODULE/2;       // 50% de duty cycle (meio brilho)
uint16_t duty_25 = TPM_MODULE/4 *3;
uint16_t duty_0 = TPM_MODULE;




int main(void)
{
    int ondi = 1, ones = 2;
    // Inicializa o módulo TPM2 com:
    // - base do TPMx
    // - fonte de clock PLL/FLL (TPM_CLK)
    // - valor do registrador MOD
    // - tipo de clock (TPM_CLK)
    // - prescaler de 1 a 128 (PS)
    // - modo de operação EDGE_PWM
    pwm_tpm_Init(TPM0, TPM_PLLFLL, TPM_MODULE, TPM_CLK, PS_128, EDGE_PWM);


    // Inicializa o canal 0 do TPM0 para gerar sinal PWM na porta GPIOB_18
    // - modo TPM_PWM_H (nível alto durante o pulso)
    pwm_tpm_Ch_Init(TPM0, ondi, TPM_PWM_H, GPIOA, 4); //enab direita
    pwm_tpm_Ch_Init(TPM0, ones, TPM_PWM_H, GPIOA, 5); //enab esquerda


    gpio_pin_configure(gpioa_dev, 12, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpioa_dev, 13, GPIO_OUTPUT_INACTIVE);
    gpio_pin_configure(gpiob_dev, 0, GPIO_OUTPUT_ACTIVE);
    gpio_pin_configure(gpiob_dev, 1, GPIO_OUTPUT_INACTIVE);


    // Loop infinito
    for (;;)
    {
        // O programa poderia alterar o duty cycle dinamicamente aqui se desejado
        pwm_tpm_CnV(TPM0, ondi, duty_0);
        pwm_tpm_CnV(TPM0, ones, duty_0);
        k_msleep(SLEEP_TIME_MS*3);
       
        pwm_tpm_CnV(TPM0, ondi, duty_25);
        pwm_tpm_CnV(TPM0, ones, duty_25);
        k_msleep(SLEEP_TIME_MS*3);


        pwm_tpm_CnV(TPM0, ondi, duty_50);
        pwm_tpm_CnV(TPM0, ones, duty_50);
        k_msleep(SLEEP_TIME_MS*3);


        pwm_tpm_CnV(TPM0, ondi, duty_75);
        pwm_tpm_CnV(TPM0, ones, duty_75);
        k_msleep(SLEEP_TIME_MS*3);


        pwm_tpm_CnV(TPM0, ondi, duty_100);
        pwm_tpm_CnV(TPM0, ones, duty_100);
        k_msleep(SLEEP_TIME_MS*3);
    }


    return 0;
}


 Parte do sensor ultrassonico
ultrassonico_init();
while (1)
{
  double d;
  d = ultrassonico_ler();
  printk("%fcm \n", d);
}
*/

