<?php

namespace App\Entity;

use Doctrine\ORM\Mapping as ORM;

#[ORM\Entity]
#[ORM\Table(name: "programme", indexes: [
    new ORM\Index(name: "fk_programme_evenement", columns: ["evenement_id"])
])]
class Programme
{
    #[ORM\Id]
    #[ORM\GeneratedValue(strategy: "IDENTITY")]
    #[ORM\Column(type: "integer")]
    private ?int $id = null;

    #[ORM\Column(type: "string", length: 255)]
    private string $activite;

    #[ORM\Column(type: "time")]
    private \DateTimeInterface $heurDebut;

    #[ORM\Column(type: "time")]
    private \DateTimeInterface $heurFin;

    #[ORM\ManyToOne(targetEntity: "Evenement")]
    #[ORM\JoinColumn(name: "evenement_id", referencedColumnName: "id")]
    private ?Evenement $evenement = null;

    public function getId(): ?int
    {
        return $this->id;
    }

    public function getActivite(): string
    {
        return $this->activite;
    }

    public function setActivite(string $activite): static
    {
        $this->activite = $activite;
        return $this;
    }

    public function getHeurDebut(): \DateTimeInterface
    {
        return $this->heurDebut;
    }

    public function setHeurDebut(\DateTimeInterface $heurDebut): static
    {
        $this->heurDebut = $heurDebut;
        return $this;
    }

    public function getHeurFin(): \DateTimeInterface
    {
        return $this->heurFin;
    }

    public function setHeurFin(\DateTimeInterface $heurFin): static
    {
        $this->heurFin = $heurFin;
        return $this;
    }

    public function getEvenement(): ?Evenement
    {
        return $this->evenement;
    }

    public function setEvenement(?Evenement $evenement): static
    {
        $this->evenement = $evenement;
        return $this;
    }
}
