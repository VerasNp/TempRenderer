# Sistema de iluminação

Documentação da leitura das fontes de luz da cena e do cálculo de iluminação
e sombras, com exemplos de configuração para luzes spot e direcionais.

## Fluxo geral

1. `ProjectConfig::loadFromFile()` carrega o JSON do projeto.
   `SceneConfig::loadConfig()` percorre as entradas de `scene.lights`.
2. `LightConfig::loadConfig()` identifica cada tipo e lê seus parâmetros.
3. `SceneComposer::compose()` instancia as fontes e as registra na cena.
   O construtor de `Light` normaliza a direção e pré-calcula os cossenos
   dos ângulos do spot.
4. Quando um raio da câmera atinge um objeto, `PhongIntegrator::li()`
   soma a contribuição ambiente e calcula a iluminação direta de cada fonte.
   Se as sombras estiverem habilitadas, verifica a visibilidade de cada amostra
   antes de somar sua contribuição.
5. `SamplerIntegrator::render()` grava a cor de cada pixel no `Canvas`, que
   é enviado ao OpenGL para exibição.

## Arquivos e funções principais

| Arquivo | Responsabilidade |
| --- | --- |
| [`SceneConfig.cpp`](../../src/temprenderer/core/config/SceneConfig.cpp) | Percorre as fontes declaradas em `scene.lights`. |
| [`LightConfig.hpp`](../../include/temprenderer/core/config/LightConfig.hpp) e [`LightConfig.cpp`](../../src/temprenderer/core/config/LightConfig.cpp) | Definem os tipos, valores padrão e leitura dos parâmetros de cada fonte. |
| [`SceneComposer.cpp`](../../src/temprenderer/scene/SceneComposer.cpp) | Cria as instâncias de `Light` com os parâmetros da configuração. |
| [`Light.hpp`](../../include/temprenderer/renderer/Light.hpp) | Normaliza a direção, amostra posições da luz de área e calcula a atenuação angular do spot. |
| [`PhongIntegrator.cpp`](../../src/temprenderer/renderer/PhongIntegrator.cpp) | Calcula a iluminação ambiente e direta, verifica oclusão e combina as contribuições. |
| [`light_render_test.cpp`](../../tests/renderer/light_render_test.cpp) | Verifica a transição do spot, a uniformidade da direcional e o alcance dos raios de sombra. |

## Tipos de luz disponíveis

Cada entrada de `scene.lights` usa `type` para selecionar a fonte. Os campos
`color` e `intensity` controlam a cor RGB e a intensidade.

- **`ambient`** contribui com iluminação ambiente em toda a cena, sem raios
  de sombra.
- **`point`** emite a partir de `position` em todas as direções.
- **`area`** distribui a emissão em um retângulo no plano XY, centrado em
  `position`, com dimensões `width` e `height`. Com ambas as dimensões
  positivas, o integrador usa uma grade de 4 × 4 amostras para produzir
  sombras suaves.
- **`spot`** emite a partir de `position`, dentro de um cone orientado por
  `direction`. Os campos `inner_angle` e `outer_angle` valem 20° e 30° por
  padrão.
- **`directional`** emite raios paralelos no sentido de `direction`, com
  direção constante em toda a cena. O cálculo independe de `position`.

Para spot e direcional, `direction` aponta no sentido de propagação da luz.
Quando omitido ou quando seu comprimento é zero, a implementação usa
`(0, 0, -1)`.

### Exemplo de configuração

Substitua a lista de luzes do JSON do projeto por esta configuração.

```json
"lights": [
  {
    "type": "spot",
    "position": { "x": 0, "y": 35, "z": -45 },
    "direction": { "x": 0, "y": -55, "z": -55 },
    "inner_angle": 12,
    "outer_angle": 25,
    "intensity": 1.0,
    "color": { "r": 255, "g": 225, "b": 180 }
  },
  {
    "type": "directional",
    "direction": { "x": 1, "y": -2, "z": -1 },
    "intensity": 0.8,
    "color": { "r": 190, "g": 220, "b": 255 }
  }
]
```

## Amostragem e sombras

Os ângulos do spot são medidos em graus a partir do eixo do cone. O ângulo
externo é limitado ao intervalo de 0° a 90° e o interno ao intervalo de 0°
até o ângulo externo. `Light::spotFalloff()` compara o eixo do cone com a
direção da fonte até o ponto atingido. Até o ângulo interno, a contribuição
tem peso 1. Entre os limites, o peso diminui suavemente até zero. Ângulos
iguais produzem uma borda abrupta.

Para iluminar a superfície com uma luz direcional, o integrador usa o oposto
de `direction`, pois o vetor de iluminação aponta da superfície para a fonte.
Com `shadows = true` em `[render]`, o integrador desloca a origem do raio de
sombra ao longo da normal geométrica para evitar que ele atinja a própria
superfície. Nas luzes pontuais, spot e de área, a verificação termina na
posição amostrada da fonte. Na direcional, o raio verifica oclusão sem um
limite de distância.

## Exemplo no projeto

A partir da raiz do repositório, execute `make run` e clique em **Render**.
Para escolher a cena explicitamente, use `make run PROJECT=teste-luzes.json`.
A forma `make run project=test-luzes` também abre a demonstração.
A cena [`teste-luzes.json`](../../teste-luzes.json) já inclui as duas fontes. Para comparar as
fontes, deixe uma entrada por vez e reinicie o programa após editar o JSON.
Observe a transição na borda do spot e a direção das sombras no piso com a luz
direcional. Alterne `shadows` no `config.toml` para comparar a cena com e sem
sombras.

Execute `make test` para rodar a suíte automatizada, incluindo os testes de
renderização das duas fontes.
